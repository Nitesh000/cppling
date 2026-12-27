// raii_file: solution

#pragma once

#include <cstdio>
#include <stdexcept>
#include <string>
#include <string_view>

class File {
public:
    // Either the constructor succeeds and there is an open file, or it throws
    // and there is no object at all. No method has to ask "am I open?".
    File(const std::string& path, const std::string& mode) : file_(std::fopen(path.c_str(), mode.c_str())) {
        if (!file_) throw std::runtime_error("cannot open '" + path + "'");
    }

    // No null check needed, thanks to the constructor. A destructor must not
    // throw, so an error from fclose is lost here. Programs that must know
    // (databases, editors) add a close() that reports it, and keep the
    // destructor as the safety net.
    ~File() { std::fclose(file_); }

    // Later, in the chapter about moves, you'll learn to hand such an object
    // over to a new owner without copying it.
    File(const File&) = delete;
    File& operator=(const File&) = delete;

    void write_line(std::string_view text) {
        // fwrite takes a length, so it works for a string_view. fputs would
        // need a '\0' at the end, which a string_view doesn't promise.
        std::fwrite(text.data(), 1, text.size(), file_);
        std::fputc('\n', file_);
    }

    bool read_line(std::string& line) {
        line.clear();
        // fgetc returns int, not char: EOF has to differ from every character.
        int c = std::fgetc(file_);
        if (c == EOF) return false;
        for (; c != EOF && c != '\n'; c = std::fgetc(file_)) line += static_cast<char>(c);
        return true;
    }

private:
    std::FILE* file_;
};

// In daily work you would use std::ofstream and std::ifstream, which are RAII
// classes just like this one. The pattern is what matters: you'll write it
// again for sockets, locks, database handles and everything else from C.
