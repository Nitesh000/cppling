// Finding and starting the learner's editor.
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "core/course.hpp"

namespace cppling {

struct EditorCommand {
    std::vector<std::string> argv;  // with the file
    bool takes_over = false;        // runs inside the terminal, like vim
};

// CPPLING_EDITOR wins, then the editor whose terminal we run in, then VISUAL
// and EDITOR, then `code`, then whatever the desktop opens the file with.
std::optional<EditorCommand> editor_command(const fs::path& file, int line = 0);

// Starts it, and waits only when it takes over the terminal. False when it
// can't be started or reports an error.
bool run_editor(const EditorCommand& cmd);

}  // namespace cppling
