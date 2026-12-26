// The curriculum: which chapters and exercises exist, in which order, and the
// hints and settings that go with them.
#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace cppling {

namespace fs = std::filesystem;

enum class Mode {
    run,     // build the program, run it, compare what it prints
    test,    // build the exercise with its tests and run them
    mutate,  // the learner writes tests; they must catch planted bugs
    cmake,   // configure and build with CMake, then run ctest
};

// A planted bug: `old_text` is replaced by `new_text` in `file`, and the
// learner's tests are expected to notice.
struct Mutant {
    std::string desc, file, old_text, new_text;
};

struct Chapter;

struct Exercise {
    std::string id;     // unique, e.g. "vectors1"
    std::string dir;    // folder inside the chapter, e.g. "01_vectors1"
    std::string title;
    std::string kind;   // fix, complete, predict, debug, write tests, optimize, refactor, project
    Mode mode = Mode::test;
    int level = 1;      // 1 to 5 stars
    std::vector<std::string> edit;      // files the learner changes, main one first
    std::vector<std::string> concepts;
    std::vector<std::string> docs;
    std::vector<std::string> hints;
    std::string expect;                 // run mode: expected output
    std::string input;                  // run mode: text for standard input
    std::string sanitize = "address";   // "address" (with undefined), "thread", "none"
    bool optimize = false;              // -O2 instead of -O0
    int timeout = 10;                   // seconds the program may run
    std::vector<std::string> flags;     // extra compiler flags
    std::vector<std::string> libs;      // compiled libraries: gtest, benchmark, sqlite3
    std::vector<Mutant> mutants;

    const Chapter* chapter = nullptr;
    int number = 0;                     // 1-based position in the whole course

    int xp() const { return level * 10; }
    std::string rel_dir() const;        // exercises/04_collections/01_vectors1
    std::string rel_solution() const;   // solutions/04_collections/01_vectors1
    std::string main_file() const;      // rel_dir()/edit[0]
};

struct Chapter {
    std::string id, title, part, summary;
    std::vector<std::unique_ptr<Exercise>> exercises;
};

struct Course {
    fs::path root;
    std::vector<std::unique_ptr<Chapter>> chapters;
    std::vector<Exercise*> all;

    // By id, number, path, or an unambiguous part of an id. Throws a
    // std::runtime_error with a helpful message when nothing fits.
    Exercise& find(std::string_view query) const;
};

fs::path find_root(fs::path from);  // walks up to the folder with curriculum/
Course load_course(const fs::path& root);

std::string read_file(const fs::path& p);
void write_file(const fs::path& p, std::string_view text);  // creates folders

// "Originals": untouched copies of the exercises, one text archive per
// chapter in curriculum/originals. `reset` restores from them.
void write_originals(const Course& c);
// Restores the files in `edit`; returns the backup folder of the old version.
fs::path reset_exercise(const Course& c, const Exercise& e);
// Relative paths of exercises whose files differ from the archive.
std::vector<std::string> originals_diff(const Course& c);

}  // namespace cppling
