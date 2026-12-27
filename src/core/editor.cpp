#include "core/editor.hpp"

#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>

#include <csignal>
#include <cstdlib>
#include <set>
#include <sstream>

#include "core/process.hpp"

namespace cppling {
namespace {

std::string env(const char* name) {
    const char* v = std::getenv(name);
    return v ? v : "";
}

const std::set<std::string> vscode_family{"code", "codium", "cursor", "windsurf", "code-insiders", "code-oss"};
const std::set<std::string> windows{"zed", "subl", "clion", "idea", "fleet", "gedit", "gnome-text-editor", "kate", "xdg-open", "open", "mate", "bbedit", "qtcreator", "xcode"};
const std::set<std::string> plus_line{"vi", "vim", "nvim", "nano", "emacs", "micro", "kak", "joe"};

}  // namespace

std::optional<EditorCommand> editor_command(const fs::path& file, int line) {
    std::string name = env("CPPLING_EDITOR");
    if (name.empty() && env("TERM_PROGRAM") == "vscode") {
        // The forks of VS Code set the same variable, so look for them first.
        std::string hint = env("VSCODE_GIT_ASKPASS_NODE") + env("__CFBundleIdentifier");
        for (char& c : hint)
            if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        for (const char* c : {"cursor", "windsurf"})
            if (name.empty() && hint.contains(c) && have_program(c)) name = c;
        for (const char* c : {"code", "codium"})
            if (name.empty() && have_program(c)) name = c;
    }
    if (name.empty() && !env("ZED_TERM").empty() && have_program("zed")) name = "zed";
    if (name.empty()) name = env("VISUAL");
    if (name.empty()) name = env("EDITOR");
    if (name.empty() && have_program("code")) name = "code";
#ifdef __APPLE__
    if (name.empty()) name = "open -t";
#else
    if (name.empty() && !(env("DISPLAY") + env("WAYLAND_DISPLAY")).empty() && have_program("xdg-open")) name = "xdg-open";
#endif
    EditorCommand cmd;
    std::istringstream words(name);
    for (std::string w; words >> w;) cmd.argv.push_back(w);
    if (cmd.argv.empty()) return std::nullopt;

    std::string base = fs::path(cmd.argv[0]).filename().string();
    cmd.takes_over = !vscode_family.contains(base) && !windows.contains(base);
    std::string path = file.string();
    if (vscode_family.contains(base)) {
        cmd.argv.push_back("-r");
        if (line > 0) {
            cmd.argv.push_back("-g");
            path += ":" + std::to_string(line);
        }
    } else if (line > 0 && plus_line.contains(base)) {
        cmd.argv.push_back("+" + std::to_string(line));
    }
    cmd.argv.push_back(path);
    return cmd;
}

bool run_editor(const EditorCommand& cmd) {
    if (!have_program(cmd.argv.at(0))) return false;
    std::vector<char*> args;
    for (auto& a : cmd.argv) args.push_back(const_cast<char*>(a.c_str()));
    args.push_back(nullptr);
    pid_t pid = fork();
    if (pid < 0) return false;
    if (pid == 0) {
        for (int s : {SIGINT, SIGTERM, SIGPIPE, SIGWINCH, SIGHUP}) signal(s, SIG_DFL);
        if (!cmd.takes_over) {
            // A second fork, so nobody has to wait for the window to close.
            if (fork() != 0) _exit(0);
            setsid();
            int null = open("/dev/null", O_RDWR);
            for (int fd : {0, 1, 2}) dup2(null, fd);
        }
        execvp(args[0], args.data());
        _exit(127);
    }
    int status = 0;
    while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {
    }
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

}  // namespace cppling
