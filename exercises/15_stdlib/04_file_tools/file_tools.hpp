// file_tools: Files and folders
//
// std::filesystem works with paths and folders in the same way on every system. A
// path isn't just text. It knows its parts, and `/` joins them:
//
//     namespace fs = std::filesystem;
//     fs::path p = fs::path("music") / "live" / "song.old.mp3";
//     p.parent_path()  music/live      p.filename()   song.old.mp3
//     p.stem()         song.old        p.extension()  .mp3
//
//     for (const fs::directory_entry& entry : fs::directory_iterator("music"))
//         if (entry.is_regular_file()) use(entry.path(), entry.file_size());
//
// recursive_directory_iterator also visits the folders inside. Neither promises any
// order!
//
// Programs crash and batteries run empty, also in the middle of saving. Then half a
// file is left, and the old version is gone. Careful programs write the new text into
// another file *in the same folder* and then rename it. Renaming happens completely
// or not at all, so there is always one good version.
//
// YOUR TASK: write the four functions.
//
// Check it:  ./cppling check file_tools
// Stuck?     ./cppling hint file_tools

#pragma once

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;

// All regular files in `folder` and the folders inside it, as paths relative to
// `folder` with / between the parts ("live/song.mp3"), from A to Z.
inline std::vector<std::string> list_files(const fs::path& folder) {
    return {};  // TODO
}

// How many bytes do the files with each extension use, inside folders too?
// Files without an extension are counted under "".
inline std::map<std::string, std::uintmax_t> bytes_by_extension(const fs::path& folder) {
    return {};  // TODO
}

// A name that is still free, in the same folder. If photo.jpg exists: "photo (1).jpg",
// then "photo (2).jpg", and so on. If it doesn't exist: the path itself.
inline fs::path free_name(const fs::path& wanted) {
    return {};  // TODO
}

// Replaces the content of `file` safely, as described above. The other file is called
// like the real one, with ".tmp" at the end. Throws std::runtime_error if it can't be
// written.
inline void save_safely(const fs::path& file, const std::string& text) {
    // TODO
}
