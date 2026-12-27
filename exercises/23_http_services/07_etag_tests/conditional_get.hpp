// The code you test. It is correct: don't change it.
#pragma once

#include <string>
#include <string_view>

struct Document {
    std::string content;
    int version = 1;
};

struct Reply {
    int status = 0;
    std::string body;
    std::string etag;
};

// Answers "GET this document". `if_none_match` is the value of the header with that name,
// or empty if the client didn't send it.
//
// * The ETag of a document is its version in quotes, with a v: "v7" (the quotes included).
//   Every reply contains it.
// * Normally the reply is 200 with the content.
// * If the client already has this version, it is 304 (Not Modified) with an empty body.
//   The client has it if if_none_match
//     - is the ETag, or
//     - is a list, separated by commas, that contains the ETag: "v5", "v7". Spaces around
//       the commas are optional. Or
//     - contains the ETag with W/ in front ("weak"): W/"v7". Or
//     - is a single star: *
inline Reply conditional_get(const Document& document, std::string_view if_none_match) {
    const std::string etag = "\"v" + std::to_string(document.version) + "\"";
    bool known = if_none_match == "*";
    while (!if_none_match.empty()) {
        auto comma = if_none_match.find(',');
        std::string_view tag = if_none_match.substr(0, comma);
        if_none_match.remove_prefix(comma == std::string_view::npos ? if_none_match.size() : comma + 1);
        while (tag.starts_with(' ')) tag.remove_prefix(1);
        while (tag.ends_with(' ')) tag.remove_suffix(1);
        if (tag.starts_with("W/")) tag.remove_prefix(2);
        if (tag == etag) known = true;
    }
    if (known) return {304, "", etag};
    return {200, document.content, etag};
}
