#include "scooby/pak_image.hpp"

#include <algorithm>
#include <atomic>
#include <charconv>
#include <chrono>
#include <cstdio>
#include <string_view>
#include <fstream>
#include <random>
#include <string>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

namespace scooby {
namespace {

PakImage::Image read_image(const std::filesystem::path& path) {
    std::ifstream stream(path, std::ios::binary);
    if (!stream) throw PakError(PakErrorCode::open_failed, "Cannot open Controller Pak image");
    PakImage::Image data{};
    stream.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(data.size()));
    if (stream.gcount() != static_cast<std::streamsize>(data.size()) || stream.peek() != EOF)
        throw PakError(PakErrorCode::wrong_size, "Controller Pak image must be exactly 32768 bytes");
    if (stream.bad()) throw PakError(PakErrorCode::io_failed, "Controller Pak read failed");
    return data;
}

// Each new accessory has its own ID, repeated at the four standard offsets.
// Directory and data pages start clear. No game note is preinstalled.
PakImage::Image new_image() {
    PakImage::Image image{};
    PakImage::Block id{};
    std::random_device random;
    for (unsigned i = 4; i < 24; ++i) id[i] = static_cast<uint8_t>(random());
    id[25] = 1; // Controller Pak
    id[26] = 1; // 32 KiB bank
    uint16_t sum = 0, inverse = 0;
    for (unsigned i = 0; i < 28; i += 2) {
        const uint16_t word = uint16_t(id[i] << 8 | id[i + 1]);
        sum += word;
        inverse += uint16_t(~word);
    }
    id[28] = uint8_t(sum >> 8);
    id[29] = uint8_t(sum);
    id[30] = uint8_t(inverse >> 8);
    id[31] = uint8_t(inverse);
    for (unsigned offset : {0x20, 0x60, 0x80, 0xC0})
        std::copy(id.begin(), id.end(), image.begin() + offset);

    // Pages 1 and 2 each contain the index table for the 123 free pages.
    for (unsigned offset : {0x100, 0x200}) {
        for (unsigned page = 5; page < 128; ++page) {
            image[offset + 2 * page + 1] = 3;
            image[offset + 1] += 3;
        }
    }
    return image;
}

#ifdef _WIN32
struct TemporaryImage {
    std::filesystem::path path;
    HANDLE handle = INVALID_HANDLE_VALUE;
    bool owned = false;
    ~TemporaryImage() {
        if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle);
        if (owned) DeleteFileW(path.c_str());
    }
};

void store_image(const std::filesystem::path& path, const PakImage::Image& data, bool replace) {
    static std::atomic_uint64_t sequence{0};
    TemporaryImage temporary;
    for (unsigned attempt = 0; attempt < 16; ++attempt) {
        temporary.path = path;
        temporary.path += L".scooby-tmp-" + std::to_wstring(GetCurrentProcessId()) +
                          L"-" + std::to_wstring(sequence.fetch_add(1));
        temporary.handle = CreateFileW(temporary.path.c_str(), GENERIC_WRITE, 0, nullptr,
                                      CREATE_NEW, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, nullptr);
        if (temporary.handle != INVALID_HANDLE_VALUE) { temporary.owned = true; break; }
        if (GetLastError() != ERROR_FILE_EXISTS && GetLastError() != ERROR_ALREADY_EXISTS)
            throw PakError(PakErrorCode::io_failed, "Cannot create temporary Controller Pak image");
    }
    if (!temporary.owned)
        throw PakError(PakErrorCode::io_failed, "Temporary Controller Pak filenames are occupied");
    std::size_t offset = 0;
    while (offset < data.size()) {
        DWORD written = 0;
        if (!WriteFile(temporary.handle, data.data() + offset,
                       static_cast<DWORD>(data.size() - offset), &written, nullptr) || written == 0)
            throw PakError(PakErrorCode::io_failed, "Controller Pak write failed");
        offset += written;
    }
    if (!FlushFileBuffers(temporary.handle))
        throw PakError(PakErrorCode::io_failed, "Controller Pak flush failed");
    HANDLE closing = temporary.handle;
    temporary.handle = INVALID_HANDLE_VALUE;
    if (!CloseHandle(closing))
        throw PakError(PakErrorCode::io_failed, "Controller Pak close failed");
    if (!MoveFileExW(temporary.path.c_str(), path.c_str(),
                     (replace ? MOVEFILE_REPLACE_EXISTING : 0) | MOVEFILE_WRITE_THROUGH))
        throw PakError(PakErrorCode::io_failed, "Controller Pak replacement failed");
    temporary.owned = false;
}
#else
void store_image(const std::filesystem::path& path, const PakImage::Image& data, bool replace) {
    auto temporary = path.string() + ".tmp-XXXXXX";
    int fd = mkstemp(temporary.data());
    if (fd < 0) throw PakError(PakErrorCode::io_failed, "Cannot create temporary Controller Pak image");
    try {
        std::size_t offset = 0;
        while (offset < data.size()) {
            auto written = ::write(fd, data.data() + offset, data.size() - offset);
            if (written < 0 && errno == EINTR) continue;
            if (written <= 0) throw PakError(PakErrorCode::io_failed, "Controller Pak write failed");
            offset += static_cast<std::size_t>(written);
        }
        if (fsync(fd) != 0) throw PakError(PakErrorCode::io_failed, "Controller Pak flush failed");
        const int result = ::close(fd);
        fd = -1;
        if (result != 0) throw PakError(PakErrorCode::io_failed, "Controller Pak close failed");
        int status = replace ? ::rename(temporary.c_str(), path.c_str())
                             : ::link(temporary.c_str(), path.c_str());
        if (status != 0) throw PakError(PakErrorCode::io_failed, "Controller Pak replacement failed");
        if (!replace) ::unlink(temporary.c_str());
    } catch (...) {
        if (fd >= 0) ::close(fd);
        ::unlink(temporary.c_str());
        throw;
    }
    int dir = ::open(path.parent_path().c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (dir >= 0) {
        fsync(dir);
        ::close(dir);
    }
}
#endif

namespace fs=std::filesystem;
using Backup=PakImage::Backup;

uint32_t checksum(const PakImage::Image& image) {
    uint32_t crc=0xffffffffu;
    for(auto byte:image) {
        crc^=byte;
        for(int i=0;i<8;++i) crc=(crc>>1)^((crc&1)?0xedb88320u:0u);
    }
    return ~crc;
}

fs::path backup_folder(const fs::path& path) {
    auto directory=path.parent_path()/"backups";
    const auto status=fs::symlink_status(directory);
    if(fs::exists(status) && !fs::is_directory(status))
        throw PakError(PakErrorCode::open_failed,"Cannot use this backup directory");
    return directory;
}

std::string backup_name(Backup entry) {
    return "pak-"+std::to_string(entry.milliseconds)+"-"+std::to_string(entry.crc)+".mpk";
}

// Only manage names we could have written. Leave manually saved files alone.
bool parse_backup(std::string_view name,Backup& entry) {
    if(!name.starts_with("pak-") || !name.ends_with(".mpk")) return false;
    name.remove_prefix(4);
    name.remove_suffix(4);
    const auto dash=name.find('-');
    if(dash==std::string_view::npos || !dash || dash>15 || name.size()<=dash+1 ||
        name[0]=='0' || (name[dash+1]=='0' && name.size()>dash+2)) return false;
    const auto number=[](std::string_view s,auto& value) {
        const auto end=s.data()+s.size();
        const auto result=std::from_chars(s.data(),end,value);
        return result.ec==std::errc{} && result.ptr==end;
    };
    return number(name.substr(0,dash),entry.milliseconds) && entry.milliseconds>0 &&
           number(name.substr(dash+1),entry.crc);
}

PakImage::Image read_backup(const fs::path& directory,Backup entry) {
    if(!fs::is_directory(fs::symlink_status(directory)))
        throw PakError(PakErrorCode::open_failed,"Invalid Controller Pak backup directory");
    const auto file=directory/backup_name(entry);
    if(!fs::is_regular_file(fs::symlink_status(file)))
        throw PakError(PakErrorCode::open_failed,"Backup is no longer available");
    auto bytes=read_image(file);
    if(checksum(bytes)!=entry.crc) throw PakError(PakErrorCode::io_failed,"Backup checksum mismatch");
    return bytes;
}

void prune(const fs::path& path) noexcept {
    // An interrupted restore must never discard the requested backup.
    // Pruning happens only after both required writes have succeeded.
    try {
        const auto entries=PakImage::history(path);
        for(size_t i=PakImage::backup_limit;i<entries.size();++i) {
            std::error_code ignored;
            fs::remove(backup_folder(path)/backup_name(entries[i]),ignored);
        }
    } catch(const std::exception& error) {
        std::fprintf(stderr,"Could not rotate Controller Pak backups: %s\n",error.what());
    }
}
void remember(const fs::path& path,const PakImage::Image& previous) {
    const auto folder=backup_folder(path);
    fs::create_directories(folder);
    auto older=PakImage::history(path);
    const auto crc=checksum(previous);
    if(!older.empty() && older.front().crc==crc) {
        try { if(read_backup(folder,older.front())==previous) return; }
        catch(const PakError&) {} // Keep a fresh copy if the newest one was damaged.
    }
    using namespace std::chrono;
    int64_t stamp=duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
    if(!older.empty()) stamp=std::max(stamp,older.front().milliseconds+1);
    if(stamp<=0 || stamp>999999999999999LL)
        throw PakError(PakErrorCode::io_failed,"Cannot assign a backup time");
    store_image(folder/backup_name({stamp,crc}),previous,false);
}
} // namespace

std::vector<PakImage::Backup> PakImage::history(const std::filesystem::path& path) {
    auto folder=backup_folder(path);
    std::vector<Backup> entries;
    const auto status=fs::symlink_status(folder);
    if(fs::exists(status) && !fs::is_directory(status))
        throw PakError(PakErrorCode::open_failed,"Invalid Controller Pak backup directory");
    if(fs::is_directory(status)) {
        for(const auto& file:fs::directory_iterator(folder)) {
            Backup entry{};
            std::error_code error;
            auto name=file.path().filename().u8string();
            if(parse_backup({reinterpret_cast<const char*>(name.data()),name.size()},entry) &&
               fs::is_regular_file(file.symlink_status(error)) && !error)
                entries.push_back(entry);
        }
        std::sort(entries.begin(),entries.end(),[](const Backup& a,const Backup& b){
            return a.milliseconds!=b.milliseconds ? a.milliseconds>b.milliseconds : a.crc>b.crc;
        });
    }
    return entries;
}

void PakImage::restore(const std::filesystem::path& path,Backup selection) {
    PakSession lock(path,false);
    // Read and verify before archiving the current image. The selected item
    // might be the oldest in a full rotation.
    const auto backup=read_backup(backup_folder(path),selection);
    const auto status=fs::symlink_status(path);
    if(!fs::exists(status)) {
        store_image(path,backup,false);
        return;
    }
    if(!fs::is_regular_file(status)) throw PakError(PakErrorCode::open_failed,"Invalid Controller Pak file");
    const auto current=read_image(path);
    if(current==backup) return;
    remember(path,current);
    if(read_image(path)!=current)
        throw PakError(PakErrorCode::changed_on_disk,"Controller Pak changed during restore");
    store_image(path,backup,true);
    prune(path);
}

PakSession::PakSession(const std::filesystem::path& path,bool create_if_missing) {
    if (!path.parent_path().empty()) std::filesystem::create_directories(path.parent_path());
    auto lock = path;
    lock += ".lock";
#ifdef _WIN32
    handle_ = CreateFileW(lock.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (handle_ == INVALID_HANDLE_VALUE)
        throw PakError(PakErrorCode::open_failed, "Controller Pak is already in use or cannot be locked");
#else
    fd_ = ::open(lock.c_str(), O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600);
    if (fd_ < 0 || flock(fd_, LOCK_EX | LOCK_NB) != 0) {
        if (fd_ >= 0) ::close(fd_);
        throw PakError(PakErrorCode::open_failed, "Controller Pak is already in use or cannot be locked");
    }
#endif
    try {
        if (create_if_missing && !std::filesystem::exists(path)) store_image(path, new_image(), false);
    } catch (...) {
#ifdef _WIN32
        CloseHandle(handle_);
#else
        ::close(fd_);
#endif
        throw;
    }
}

PakSession::~PakSession() {
#ifdef _WIN32
    CloseHandle(handle_);
#else
    ::close(fd_);
#endif
}

PakImage::PakImage(const std::filesystem::path& existing_image)
    : path_(std::filesystem::absolute(existing_image).lexically_normal()),
      bytes_(read_image(path_)), original_(bytes_) {}

PakImage::Block PakImage::read_block(std::size_t index) const {
    if (index >= block_count) throw std::out_of_range("Controller Pak block index out of range");
    Block result{};
    std::copy_n(bytes_.begin() + index * block_size, block_size, result.begin());
    return result;
}

void PakImage::write_block(std::size_t index, std::span<const std::uint8_t, block_size> data) {
    if (index >= block_count) throw std::out_of_range("Controller Pak block index out of range");
    Block staged{};
    std::copy(data.begin(), data.end(), staged.begin());
    std::copy(staged.begin(), staged.end(), bytes_.begin() + index * block_size);
}

bool PakImage::flush() {
    if (!dirty()) return false;
    // Detect changes already visible on disk. This is not a multi-process lock;
    // a host must ensure exclusive writer ownership while an image is open.
    if (read_image(path_) != original_)
        throw PakError(PakErrorCode::changed_on_disk, "Controller Pak changed outside this instance");
    // The host coalesces the game's bursts of 32-byte writes. Snapshot the
    // last persisted image once per changed flush, never a partially edited block.
    store_image(path_, bytes_, true);
    if(backups_) {
        // Skip an unused Pak. The first note is created before there is a
        // previous game to restore. Every entry thereafter covers all slots.
        const auto begin=original_.begin()+0x300;
        if (std::any_of(begin, begin+0x200, [](uint8_t value){ return value!=0; })) {
            try {
                remember(path_, original_);
                prune(path_);
            } catch (const std::exception& error) {
                std::fprintf(stderr, "Controller Pak saved, backup failed: %s\n", error.what());
            }
        }
    }
    original_ = bytes_;
    return true;
}

} // namespace scooby
