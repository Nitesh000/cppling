// http_request: What a browser really says
//
// HTTP/1.1 is text. Behind every click, something like this travels through a TCP
// connection:
//
//     POST /notes?draft=1 HTTP/1.1\r\n      the request line: method, target, version
//     Host: example.org\r\n                 headers, "Name: value"
//     Content-Length: 5\r\n
//     \r\n                                  an empty line: end of the headers
//     hello                                 the body, exactly Content-Length bytes
//
// Names of headers may be written in any mixture of capital and small letters.
//
// Being generous with broken input sounds friendly, but it is dangerous here. If a
// proxy and your server disagree where a request ends, an attacker can hide a second
// request in the first ("request smuggling"). So: refuse everything unclear.
//
// YOUR TASK: write `parse_request`. `input` is what has arrived so far. In this order:
//
// * No "\r\n\r\n" yet: `incomplete`. Our caller reads more and tries again.
// * The request line has exactly three parts, separated by single spaces, none empty.
//   The method has only capital letters A-Z, the target starts with '/'. Otherwise:
//   `bad_request`. If the version isn't "HTTP/1.1" or "HTTP/1.0": `bad_version`.
// * Each header has a ':', and a name before it that isn't empty and contains no space
//   and no tab. Otherwise: `bad_request`. Store names in small letters. Remove spaces
//   and tabs around the value. If a name comes twice, join the values with ", ".
// * Content-Length must be digits only, at most 1'000'000, and must not come twice.
//   Otherwise: `bad_request`. Without it, the body is empty.
// * If the body hasn't arrived completely: `incomplete`.
// * `consumed` is the size of the whole request. The next one may follow directly.
//
// Check it:  ./cppling check http_request
// Stuck?     ./cppling hint http_request
#pragma once

#include <cstddef>
#include <expected>
#include <map>
#include <string>
#include <string_view>

enum class ParseError { incomplete, bad_request, bad_version };

struct Request {
    std::string method;
    std::string target;
    std::string version;
    std::map<std::string, std::string> headers;
    std::string body;
    std::size_t consumed = 0;
};

inline std::expected<Request, ParseError> parse_request(std::string_view input) {
    // TODO
    (void)input;
    return Request{};
}
