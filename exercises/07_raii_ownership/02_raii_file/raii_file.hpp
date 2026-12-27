// raii_file: The file that closes itself
//
// The C library opens files with `std::fopen` and wants you to call
// `std::fclose` later. Forget it, return early or throw in between, and the
// file stays open and the last lines may never reach the disk.
//
// C++ has a cure with a terrible name: RAII, "resource acquisition is
// initialisation". The constructor takes the resource, the destructor gives it
// back. The object IS the open file, and the closing brace closes it:
//
//     class Umbrella {
//     public:
//         Umbrella()  { open_up(); }
//         ~Umbrella() { fold(); }
//     };
//
// One danger: a copy of the object would close the same file a second time. So
// such classes forbid copies, by writing `= delete` after the copy functions:
//
//     Umbrella(const Umbrella&) = delete;
//     Umbrella& operator=(const Umbrella&) = delete;
//
// YOUR TASK: finish the class File.
//   1. The constructor opens `path` with `mode` ("r", "w", "a") using
//      std::fopen. If that returns nullptr, throw std::runtime_error with a
//      message that contains the path.
//   2. write_line writes the text and a '\n' (std::fwrite, std::fputc).
//   3. read_line reads up to the next '\n' and returns false when nothing is
//      left. The '\n' is not part of `line`. std::fgetc returns EOF at the end.
//   4. The destructor closes the file.
//   5. File can't be copied.
//
// Check it:  ./cppling check raii_file
// Stuck?     ./cppling hint raii_file

#pragma once

#include <cstdio>
#include <stdexcept>
#include <string>
#include <string_view>

class File {
public:
    File(const std::string& path, const std::string& mode) {
        // TODO
        (void)path;
        (void)mode;
    }

    // TODO: a destructor, and no copies

    void write_line(std::string_view text) {
        // TODO
        (void)text;
    }

    bool read_line(std::string& line) {
        // TODO
        (void)line;
        return false;
    }

private:
    std::FILE* file_ = nullptr;
};
