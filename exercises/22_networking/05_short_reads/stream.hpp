// What a connection looks like to our protocol. Sockets behave like this, and so
// does the pretended connection in the tests. You don't edit this file.
#pragma once

#include <cstddef>

struct Stream {
    virtual ~Stream() = default;
    // Like recv: 1 to `size` bytes, 0 at the end of the stream, -1 for an error (see errno).
    virtual long read(char* buffer, std::size_t size) = 0;
    // Like send: how many bytes were taken, 1 to `size`, or -1 for an error (see errno).
    virtual long write(const char* data, std::size_t size) = 0;
};
