#pragma once

#include <unistd.h>

#include <string>
#include <vector>

#include "core/course.hpp"

// A course in a temporary folder, removed at the end.
struct TempCourse {
    cppling::fs::path root;

    explicit TempCourse(const std::string& toml = "") {
        static int n = 0;
        root = cppling::fs::canonical(cppling::fs::temp_directory_path()) / ("cppling-test-" + std::to_string(getpid()) + "-" + std::to_string(++n));
        cppling::fs::create_directories(root / "curriculum");
        cppling::fs::create_directories(root / "exercises");
        if (!toml.empty()) file("curriculum/01_a.toml", "id = \"01_a\"\ntitle = \"A\"\npart = \"P\"\nsummary = \"S\"\n" + toml);
    }
    ~TempCourse() {
        std::error_code ec;
        cppling::fs::remove_all(root, ec);
    }
    TempCourse(const TempCourse&) = delete;
    TempCourse& operator=(const TempCourse&) = delete;

    void file(const std::string& path, const std::string& text) const { cppling::write_file(root / path, text); }
    cppling::Course load() const { return cppling::load_course(root); }

    static std::string exercise(const std::string& id, const std::string& mode, const std::string& edit, const std::string& more = "") {
        return "\n[[exercise]]\nid = \"" + id + "\"\ndir = \"01_" + id + "\"\ntitle = \"T " + id + "\"\nkind = \"fix\"\nmode = \"" + mode + "\"\nlevel = 2\nedit = [\"" + edit +
               "\"]\nconcepts = [\"c\"]\nhints = [\"one\", \"two\"]\n" + more + "\n";
    }
};
