// json_parser: Capstone: a JSON library
//
// JSON is everywhere: every web API, every config file. Now you write the
// library that others would just include. It is a classic because it has all
// parts of a real parser on a small scale, and because parsers read text from
// strangers: every input must give a value or a clean error. Never a crash.
//
// The technique is called RECURSIVE DESCENT. Every rule of the grammar becomes
// a function, and the functions call each other like the rules do:
//
//     value  = null | true | false | number | string | array | object
//     array  = "[" ( value ( "," value )* )? "]"
//     object = "{" ( string ":" value ( "," string ":" value )* )? "}"
//     number = "-"? ( 0 | 1-9 digits* ) ( "." digits+ )? ( (e|E) (+|-)? digits+ )?
//
// All of them share one position in the text. "peek" looks at the next
// character, "take" moves on. The first character of a value already
// tells you which kind it is, so you never have to go back.
//
// YOUR TASK: write the three functions declared in json.hpp, in stages:
//
//   1. parse: null, true, false and numbers, with spaces, tabs and line breaks
//      around them. Anything after the value is an error.
//   2. Strings. Escapes: \" \\ \/ \b \f \n \r \t and \u0041. Turn \u into
//      UTF-8. Characters above FFFF are written as a pair, \uD83D\uDE00; half
//      a pair is an error. So are raw characters below 0x20 in a string.
//   3. Arrays and objects. The same key twice in one object is an error.
//   4. Errors: ParseError with the position of the first character that can't
//      be right (or one after the end if the text just stops). For a
//      number out of range, a repeated key, or half a \u pair, that is where the
//      number, the key's opening quote or the backslash stands. More than
//      max_depth open brackets are an error at the bracket that is too much.
//   5. write: compact, or with an indent. Numbers as short as possible, so
//      that parsing gives exactly the same number. Empty: [] and {}.
//   6. find: JSON Pointer. "" is the whole document. In a key, ~1 stands for
//      "/" and ~0 for "~". Array indexes have no leading zeros.
//   7. The torture test: thousands of damaged texts.
//
// The tests stop at the first stage that fails. Work through them in order.
//
// Check it:  ./cppling check json_parser
// Stuck?     ./cppling hint json_parser
#include "json.hpp"


namespace json {

Value parse(std::string_view text, std::size_t max_depth) {
    // TODO. A class with the text and the position as members is a good start.
    // It belongs above this function, in an anonymous namespace.
    return {};
}

std::string write(const Value& value, int indent) {
    // TODO
    return "";
}

const Value* find(const Value& root, std::string_view pointer) {
    // TODO
    return nullptr;
}

}  // namespace json
