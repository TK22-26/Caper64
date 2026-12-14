#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <stdexcept>
#include <vector>

namespace scooby {

enum class PakErrorCode { open_failed, wrong_size, io_failed, changed_on_disk };

class PakError : public std::runtime_error {
public:
    PakError(PakErrorCode code, const char* message) : std::runtime_error(message), code_(code) {}
    PakErrorCode code() const noexcept { return code_; }
private:
    PakErrorCode code_;
};

// Own the sidecar lock for the entire session, including the final flush.
// A missing Pak is created with an empty single-bank filesystem.
class PakSession final {
public:
    explicit PakSession(const std::filesystem::path& path, bool create_if_missing=true);
    ~PakSession();
    PakSession(const PakSession&) = delete;
    PakSession& operator=(const PakSession&) = delete;
private:
#ifdef _WIN32
    void* handle_;
#else
    int fd_;
#endif
};

// Raw storage only. Formatting, PFS semantics, PIF protocol, guest byte order,
// device presence and completion scheduling belong to the device/OS adapter.
// One owning host thread writes an image; concurrent writers are unsupported.
class PakImage final {
public:
    static constexpr std::size_t image_size = 32768;
    static constexpr std::size_t block_size = 32;
    static constexpr std::size_t block_count = image_size / block_size;
    using Image = std::array<std::uint8_t, image_size>;
    using Block = std::array<std::uint8_t, block_size>;

    explicit PakImage(const std::filesystem::path& existing_image);
    PakImage(const PakImage&) = delete;
    PakImage& operator=(const PakImage&) = delete;
    PakImage(PakImage&&) = default;
    PakImage& operator=(PakImage&&) = default;

    Block read_block(std::size_t index) const;
    void write_block(std::size_t index, std::span<const std::uint8_t, block_size> data);
    std::span<const std::uint8_t, image_size> bytes() const noexcept { return bytes_; }
    bool dirty() const noexcept { return bytes_ != original_; }

    // Explicit persistence; destruction never writes. Returns false for no
    // changes. Errors leave dirty state available for a caller-controlled retry.
    bool flush();

    struct Backup {
        std::int64_t milliseconds;
        std::uint32_t crc;
        bool operator==(const Backup&) const = default;
    };
    static constexpr std::size_t backup_limit=10;
    void set_backups(bool enabled) noexcept { backups_=enabled; }
    static std::vector<Backup> history(const std::filesystem::path& pak);
    // Restoring owns the normal session lock and retains an undo copy.
    // A stale selection can never silently select a different backup.
    static void restore(const std::filesystem::path& pak, Backup selection);

private:
    std::filesystem::path path_;
    Image bytes_;
    Image original_;
    bool backups_=false;
};

} // namespace scooby
