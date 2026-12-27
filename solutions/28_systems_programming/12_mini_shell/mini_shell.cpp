// mini_shell: solution

#include "mini_shell.hpp"

#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

namespace {

// ---- Part 1 ------------------------------------------------------------------
// Two passes, like in every compiler: characters -> tokens -> structure. Each half
// stays simple, because quotes are gone when the second one starts.

struct Token {
    bool is_operator;  // '|' in quotes is a word, not an operator
    std::string text;
};

std::vector<Token> tokenize(std::string_view line) {
    std::vector<Token> tokens;
    std::string word;
    bool in_word = false;  // needed for '': a word can exist and be empty

    const auto finish_word = [&] {
        if (in_word) tokens.push_back({false, word});
        word.clear();
        in_word = false;
    };

    for (std::size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (c == '\'' || c == '"') {
            const auto end = line.find(c, i + 1);
            if (end == std::string_view::npos) throw SyntaxError("a quote is never closed");
            word += line.substr(i + 1, end - i - 1);
            in_word = true;
            i = end;
        } else if (c == ' ' || c == '\t' || c == '\n') {
            finish_word();
        } else if (std::strchr("|<>&;", c)) {
            finish_word();
            const bool twice = i + 1 < line.size() && line[i + 1] == c;
            // The longest match wins: ">>" is one operator, not two.
            if (twice && (c == '|' || c == '>' || c == '&')) {
                tokens.push_back({true, std::string(2, c)});
                ++i;
            } else if (c == '&') {
                throw SyntaxError("a single & is not supported");
            } else {
                tokens.push_back({true, std::string(1, c)});
            }
        } else {
            word += c;
            in_word = true;
        }
    }
    finish_word();
    return tokens;
}

}  // namespace

std::vector<Step> parse(std::string_view line) {
    std::vector<Step> steps;
    Step step;
    Command command;

    const auto finish_command = [&] {
        if (command.args.empty()) throw SyntaxError("a command is missing");
        step.pipeline.push_back(std::move(command));
        command = {};
    };
    const auto finish_step = [&](When next) {
        finish_command();
        steps.push_back(std::move(step));
        step = Step{next, {}};
    };

    const auto tokens = tokenize(line);
    if (tokens.empty()) return steps;

    for (std::size_t i = 0; i < tokens.size(); ++i) {
        const auto& [is_operator, text] = tokens[i];
        if (!is_operator) {
            command.args.push_back(text);
        } else if (text == "|") {
            finish_command();
        } else if (text == ";") {
            finish_step(When::always);
            if (i + 1 == tokens.size()) return steps;  // a ; at the end is fine
        } else if (text == "&&") {
            finish_step(When::on_success);
        } else if (text == "||") {
            finish_step(When::on_failure);
        } else {  // <  >  >>
            if (i + 1 == tokens.size() || tokens[i + 1].is_operator)
                throw SyntaxError("a file name is missing after " + text);
            const std::string& file = tokens[++i].text;
            if (text == "<") {
                command.input = file;
            } else {
                command.output = file;
                command.append = text == ">>";
            }
        }
    }
    finish_step(When::always);
    return steps;
}

// ---- Parts 2 and 3 -------------------------------------------------------------
namespace {

// Everything in here runs in the child and ends with exec or _exit.
// (std::cerr is fine because this shell has only one thread.)
[[noreturn]] void run_child(const Command& command, int in, int out) {
    // First the pipes, then the files: `a | b < file` lets the file win, as in
    // other shells.
    if (in != -1) {
        ::dup2(in, STDIN_FILENO);
        ::close(in);
    }
    if (out != -1) {
        ::dup2(out, STDOUT_FILENO);
        ::close(out);
    }

    const auto redirect = [](const std::string& file, int flags, int target) {
        if (file.empty()) return;
        const int fd = ::open(file.c_str(), flags, 0644);
        if (fd == -1) {
            std::cerr << "shell: " << file << ": " << std::strerror(errno) << '\n';
            ::_exit(1);
        }
        ::dup2(fd, target);
        ::close(fd);
    };
    redirect(command.input, O_RDONLY, STDIN_FILENO);
    redirect(command.output, O_WRONLY | O_CREAT | (command.append ? O_APPEND : O_TRUNC), STDOUT_FILENO);

    std::vector<char*> argv;
    for (const auto& a : command.args) argv.push_back(const_cast<char*>(a.c_str()));
    argv.push_back(nullptr);
    ::execvp(argv[0], argv.data());
    std::cerr << "shell: " << argv[0] << ": " << std::strerror(errno) << '\n';
    ::_exit(127);
}

int wait_for(pid_t child) {
    int status = 0;
    while (::waitpid(child, &status, 0) == -1)
        if (errno != EINTR) return 1;
    return WIFSIGNALED(status) ? 128 + WTERMSIG(status) : WEXITSTATUS(status);
}

}  // namespace

int Shell::run_pipeline(const Pipeline& pipeline) {
    const auto& first = pipeline.front().args;
    if (pipeline.size() == 1 && first[0] == "cd") {
        // The working directory belongs to a process. A child could only change
        // its own, and then it ends.
        const char* target = first.size() > 1 ? first[1].c_str() : std::getenv("HOME");
        if (target && ::chdir(target) == 0) return 0;
        std::cerr << "cd: " << (target ? target : "HOME is not set") << ": " << std::strerror(errno) << '\n';
        return 1;
    }
    if (pipeline.size() == 1 && first[0] == "exit") {
        exited_ = true;
        return first.size() > 1 ? std::atoi(first[1].c_str()) & 0xFF : last_;
    }

    std::cout.flush();  // or the children would inherit a filled buffer
    std::vector<pid_t> children;
    int in = -1;  // the reading end of the pipe from the previous command
    for (std::size_t i = 0; i < pipeline.size(); ++i) {
        int fds[2] = {-1, -1};
        const bool last = i + 1 == pipeline.size();
        if (!last && ::pipe(fds) == -1) {
            std::cerr << "shell: pipe: " << std::strerror(errno) << '\n';
            break;
        }
        const pid_t child = ::fork();
        if (child == 0) {
            if (fds[0] != -1) ::close(fds[0]);  // belongs to the next command
            run_child(pipeline[i], in, fds[1]);
        }
        // The parent keeps nothing but the reading end for the next round. If it
        // kept a writing end, no reader would ever see "end of file". If it kept
        // a reading end, `yes | head -1` would never stop.
        if (in != -1) ::close(in);
        if (fds[1] != -1) ::close(fds[1]);
        in = fds[0];
        if (child == -1) {
            std::cerr << "shell: fork: " << std::strerror(errno) << '\n';
            break;
        }
        children.push_back(child);
    }
    if (in != -1) ::close(in);

    // Start all, THEN wait. Waiting inside the loop would deadlock as soon as one
    // command prints more than its pipe can hold.
    int code = 1;
    for (pid_t child : children) code = wait_for(child);
    return children.size() == pipeline.size() ? code : 1;
}

// ---- Part 4 --------------------------------------------------------------------
int Shell::run(std::string_view line) {
    std::vector<Step> steps;
    try {
        steps = parse(line);
    } catch (const SyntaxError& e) {
        std::cerr << "shell: " << e.what() << '\n';
        return last_ = 2;
    }
    for (const auto& step : steps) {
        // A step that is skipped leaves last_ alone, so `false && a || b` runs b.
        if (step.when == When::on_success && last_ != 0) continue;
        if (step.when == When::on_failure && last_ == 0) continue;
        last_ = run_pipeline(step.pipeline);
        if (exited_) break;
    }
    return last_;
}

// Real shells add variables, *.txt, functions, and job control: each pipeline gets
// its own process group, so that Ctrl+C reaches the programs and not the shell.
