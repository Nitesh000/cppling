// mapped_file: solution

#pragma once

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

// A tiny owner for descriptors. With it, every `throw` below cleans up by itself.
class Fd {
public:
    Fd(const std::string& path, int flags) : fd_(::open(path.c_str(), flags | O_CLOEXEC)) {
        if (fd_ == -1) throw std::system_error(errno, std::generic_category(), path);
    }
    ~Fd() { ::close(fd_); }
    Fd(const Fd&) = delete;
    Fd& operator=(const Fd&) = delete;

    int get() const { return fd_; }
    std::size_t size() const {
        struct stat info {};
        if (::fstat(fd_, &info) == -1) throw std::system_error(errno, std::generic_category(), "fstat");
        return static_cast<std::size_t>(info.st_size);
    }

private:
    int fd_;
};

class MappedFile {
public:
    explicit MappedFile(const std::string& path) {
        const Fd fd(path, O_RDONLY);
        const std::size_t size = fd.size();
        if (size == 0) return;  // nothing to map, and text() is empty by default
        void* p = ::mmap(nullptr, size, PROT_READ, MAP_PRIVATE, fd.get(), 0);
        if (p == MAP_FAILED) throw std::system_error(errno, std::generic_category(), path);
        data_ = static_cast<const char*>(p);
        size_ = size;
        // For a scan from start to end, posix_madvise(..., POSIX_MADV_SEQUENTIAL)
        // tells the system to read ahead.
    }

    ~MappedFile() {
        if (data_) ::munmap(const_cast<char*>(data_), size_);
    }

    MappedFile(MappedFile&& other) noexcept
        : data_(std::exchange(other.data_, nullptr)), size_(std::exchange(other.size_, 0)) {}

    // Swap: the old mapping of *this is released when `other` dies.
    MappedFile& operator=(MappedFile&& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        return *this;
    }

    std::string_view text() const { return {data_, size_}; }

private:
    const char* data_ = nullptr;
    std::size_t size_ = 0;
};

inline std::uint64_t add_visit(const std::string& path) {
    const Fd fd(path, O_RDWR);
    std::uint64_t count = 0;
    // The size check is not only politeness. Touching a page behind the end of
    // the file gives SIGBUS, and that kills the program. The same happens if
    // somebody else shortens a file while you have it mapped: the big weakness
    // of mmap, and one reason why many databases prefer read and write.
    if (fd.size() != sizeof count) throw std::runtime_error(path + " is not a counter file");

    void* p = ::mmap(nullptr, sizeof count, PROT_READ | PROT_WRITE, MAP_SHARED, fd.get(), 0);
    if (p == MAP_FAILED) throw std::system_error(errno, std::generic_category(), path);

    // memcpy, because there is no uint64_t object in that memory, only bytes.
    std::memcpy(&count, p, sizeof count);
    ++count;
    std::memcpy(p, &count, sizeof count);
    ::munmap(p, sizeof count);
    // Other programs see the new value at once. To be safe against a power
    // failure you would also call msync(p, size, MS_SYNC) before munmap.
    return count;
}
