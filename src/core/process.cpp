#include "core/process.hpp"

#include <fcntl.h>
#include <poll.h>
#include <sys/wait.h>
#include <unistd.h>
#ifdef __linux__
#include <sys/personality.h>
#endif

#include <algorithm>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string_view>

extern char** environ;

namespace cppling {

namespace {
void set_cloexec(int fd) { fcntl(fd, F_SETFD, FD_CLOEXEC); }
}  // namespace

std::atomic<bool> cancel_requested = false;

ProcessResult run_process(const std::vector<std::string>& argv, const ProcessOptions& o) {
    using clock = std::chrono::steady_clock;
    if (cancel_requested) throw Cancelled();
    // One start at a time: between pipe() and FD_CLOEXEC, a child of another
    // thread would inherit our pipes and keep them open.
    static std::mutex starting;
    std::unique_lock lock(starting);
    int out[2], in[2], err[2];
    if (pipe(out) || pipe(in) || pipe(err)) throw std::runtime_error("cannot create a pipe");
    for (int fd : {out[0], out[1], in[0], in[1], err[0], err[1]}) set_cloexec(fd);

    std::vector<char*> args;
    for (auto& a : argv) args.push_back(const_cast<char*>(a.c_str()));
    args.push_back(nullptr);

    // The environment is put together before fork. Afterwards the child must not
    // allocate memory: another thread may have held the allocator's lock.
    std::vector<char*> env;
    for (char** e = environ; *e; ++e) {
        std::string_view name(*e);
        name = name.substr(0, name.find('=') + 1);
        if (std::ranges::none_of(o.env, [&](auto& added) { return added.starts_with(name); })) env.push_back(*e);
    }
    for (auto& e : o.env) env.push_back(const_cast<char*>(e.c_str()));
    env.push_back(nullptr);

    auto start = clock::now();
    pid_t pid = fork();
    if (pid < 0) throw std::runtime_error("cannot start a process");
    if (pid == 0) {
        setpgid(0, 0);  // its own group, so a timeout also stops its children
        dup2(in[0], 0);
        dup2(out[1], 1);
        dup2(out[1], 2);
        signal(SIGPIPE, SIG_DFL);
#ifdef __linux__
        if (o.fixed_addresses) personality(ADDR_NO_RANDOMIZE);
#endif
        environ = env.data();
        if (!o.cwd.empty() && chdir(o.cwd.c_str()) != 0) _exit(126);
        execvp(args[0], args.data());
        int code = errno;
        (void)!write(err[1], &code, sizeof code);
        _exit(127);
    }
    setpgid(pid, pid);
    close(out[1]);
    close(in[0]);
    close(err[1]);
    lock.unlock();

    ProcessResult r;
    std::signal(SIGPIPE, SIG_IGN);
    fcntl(in[1], F_SETFL, O_NONBLOCK);
    std::size_t sent = 0;
    bool input_open = true, output_open = true, reaped = false;
    if (o.input.empty()) {
        close(in[1]);
        input_open = false;
    }
    auto deadline = start + o.timeout;
    int status = 0;
    char buf[8192];
    while (output_open) {
        auto left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - clock::now()).count();
        if (left <= 0 || cancel_requested) {
            r.timed_out = !reaped;
            kill(-pid, SIGKILL);
            break;
        }
        pollfd fds[2] = {{out[0], POLLIN, 0}, {in[1], POLLOUT, 0}};
        poll(fds, input_open ? 2 : 1, static_cast<int>(std::min<long long>(left, 100)));
        if (fds[0].revents) {
            ssize_t n = read(out[0], buf, sizeof buf);
            if (n > 0) {
                if (r.output.size() < o.max_output) r.output.append(buf, static_cast<std::size_t>(n));
            } else if (n == 0) {
                output_open = false;
            }
        } else if (!reaped && waitpid(pid, &status, WNOHANG) == pid) {
            // It ended, but a background child may still hold the pipe open.
            // Read what is left, but don't wait for that child.
            reaped = true;
            kill(-pid, SIGKILL);
            deadline = std::min(deadline, clock::now() + std::chrono::milliseconds(300));
        }
        if (input_open && fds[1].revents) {
            ssize_t n = write(in[1], o.input.data() + sent, o.input.size() - sent);
            if (n > 0) sent += static_cast<std::size_t>(n);
            if (n < 0 || sent == o.input.size()) {
                close(in[1]);
                input_open = false;
            }
        }
    }
    if (input_open) close(in[1]);
    close(out[0]);
    // A program may close its output and keep running, so wait with a limit.
    while (!reaped) {
        if (waitpid(pid, &status, WNOHANG) == pid) {
            reaped = true;
        } else if (clock::now() >= deadline || cancel_requested) {
            r.timed_out = true;
            kill(-pid, SIGKILL);
            waitpid(pid, &status, 0);
            reaped = true;
        } else {
            usleep(2000);
        }
    }
    kill(-pid, SIGKILL);  // no background processes survive a check
    int code = 0;
    r.not_found = read(err[0], &code, sizeof code) == sizeof code;
    close(err[0]);
    if (cancel_requested) throw Cancelled();
    r.took = std::chrono::duration_cast<std::chrono::milliseconds>(clock::now() - start);
    if (WIFSIGNALED(status)) r.signal = WTERMSIG(status);
    if (WIFEXITED(status)) r.exit_code = WEXITSTATUS(status);
    if (r.output.size() >= o.max_output) r.output += "\n... (output cut off)\n";
    return r;
}

bool have_program(const std::string& name) {
    if (name.contains('/')) return access(name.c_str(), X_OK) == 0;
    const char* path = std::getenv("PATH");
    std::istringstream dirs(path ? path : "");
    for (std::string d; std::getline(dirs, d, ':');)
        if (access((d + "/" + name).c_str(), X_OK) == 0) return true;
    return false;
}

}  // namespace cppling
