#include "scooby/pak_image.hpp"

#include <algorithm>
#include <atomic>
#include <fstream>
#include <random>
#include <string>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <cerrno>
#include <cstdio>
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

} // namespace

PakSession::PakSession(const std::filesystem::path& path) {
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
        if (!std::filesystem::exists(path)) store_image(path, new_image(), false);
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
    store_image(path_, bytes_, true);
    original_ = bytes_;
    return true;
}

} // namespace scooby
