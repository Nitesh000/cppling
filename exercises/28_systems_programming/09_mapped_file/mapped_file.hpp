// mapped_file: Files that look like memory
//
// With `mmap` you ask the operating system to make a file appear in your memory.
// Nothing is copied at first. When you touch a page (usually 4 or 16 KiB), the
// system loads that page. So you can search a file of 50 GB with 8 GB of memory,
// and jump around in it with plain pointers.
//
//     void* p = mmap(nullptr, size, PROT_READ, MAP_PRIVATE, fd, 0);
//     if (p == MAP_FAILED) ...         // not nullptr!
//     munmap(p, size);
//
// MAP_PRIVATE keeps your changes to yourself. With MAP_SHARED and PROT_WRITE,
// what you write into the memory ends up in the file. Databases such as LMDB
// are built on this.
//
// Two facts help: you may close the file descriptor right after mmap, the
// mapping stays. And a mapping with size 0 is an error (EINVAL).
//
// YOUR TASK:
//   - `MappedFile` maps a file for reading. An empty file gives an empty text.
//     Errors throw std::system_error. It can be moved, not copied, and it
//     releases what it owns, also if the constructor throws.
//   - `add_visit` keeps a counter in the first 8 bytes of an existing file, in
//     the byte order of this machine. Add 1 through a shared mapping and return
//     the new value. A file of another size throws std::runtime_error.
//
// Check it:  ./cppling check mapped_file
// Stuck?     ./cppling hint mapped_file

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

class MappedFile {
public:
    explicit MappedFile(const std::string& path) {
        (void)path;  // TODO
    }

    // TODO: destructor and moving

    std::string_view text() const { return {data_, size_}; }

private:
    const char* data_ = nullptr;
    std::size_t size_ = 0;
};

inline std::uint64_t add_visit(const std::string& path) {
    (void)path;
    return 0;  // TODO
}
