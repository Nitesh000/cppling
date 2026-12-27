// The code you test. It is correct: don't change it.
#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

// Cuts a stream of bytes into lines, like HTTP, SMTP or Redis need it.
//
// * Feed it the bytes as they come from the network, in pieces of any size. It
//   returns the lines that are now complete, in order, and keeps the rest for later.
// * A line ends with "\n" or "\r\n". The ending is not part of the result. A '\r'
//   anywhere else is an ordinary character. Empty lines count as well.
// * A line may have up to max_length characters, not counting the ending. A longer
//   one throws std::length_error, even while its end hasn't arrived yet.
class LineDecoder {
public:
    explicit LineDecoder(std::size_t max_length) : max_length_(max_length) {}

    std::vector<std::string> feed(std::string_view bytes) {
        std::vector<std::string> lines;
        pending_ += bytes;
        std::size_t start = 0;
        for (std::size_t end; (end = pending_.find('\n', start)) != std::string::npos; start = end + 1) {
            std::string line = pending_.substr(start, end - start);
            if (line.ends_with('\r')) line.pop_back();
            if (line.size() > max_length_) throw std::length_error("line too long");
            lines.push_back(line);
        }
        pending_.erase(0, start);
        // A '\r' at the very end may belong to the ending.
        std::size_t length = pending_.size() - (pending_.ends_with('\r') ? 1 : 0);
        if (length > max_length_) throw std::length_error("line too long");
        return lines;
    }

private:
    std::size_t max_length_;
    std::string pending_;
};
