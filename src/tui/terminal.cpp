#include "tui/terminal.hpp"

#include <fcntl.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

#include <atomic>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <stdexcept>

#include "core/process.hpp"
#include "ui/ui.hpp"

namespace cppling::tui {
namespace {

termios original;
std::atomic<bool> active = false, quit = false;
int wake_pipe[2] = {-1, -1};

constexpr std::string_view enter_screen = "\x1b[?1049h\x1b[?25l\x1b[2J\x1b[H";
constexpr std::string_view leave_screen = "\x1b[0m\x1b[?25h\x1b[?1049l";

void write_all(std::string_view s) {
    while (!s.empty()) {
        auto n = write(STDOUT_FILENO, s.data(), s.size());
        if (n < 0 && errno != EINTR && errno != EAGAIN) return;
        if (n > 0) s.remove_prefix(static_cast<std::size_t>(n));
    }
}

void restore() {  // only calls what a signal handler may call
    if (!active.exchange(false)) return;
    write_all(leave_screen);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &original);
}

void activate() {
    termios raw = original;
    raw.c_iflag &= ~static_cast<tcflag_t>(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    raw.c_lflag &= ~static_cast<tcflag_t>(ECHO | ICANON | IEXTEN | ISIG);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
    active = true;
    write_all(enter_screen);
}

extern "C" void on_wake(int) {
    int saved = errno;
    (void)!write(wake_pipe[1], "w", 1);
    errno = saved;
}
extern "C" void on_quit(int) {
    quit = true;
    cancel_requested = true;
    on_wake(0);
}
extern "C" void on_crash(int s) {
    restore();
    std::signal(s, SIG_DFL);
    raise(s);
}

// Asks the terminal for its background colour. Every terminal answers the
// second question, so there is no long wait for those that ignore the first.
void detect_background() {
    if (std::getenv("CPPLING_THEME") || ui::colors() == ui::Colors::none) return;
    write_all("\x1b]11;?\x07\x1b[c");
    std::string answer;
    auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(250);
    while (!(answer.contains("\x1b[?") && answer.ends_with('c')) && std::chrono::steady_clock::now() < until) {
        pollfd p{STDIN_FILENO, POLLIN, 0};
        char buf[128];
        if (poll(&p, 1, 40) <= 0) continue;
        auto n = read(STDIN_FILENO, buf, sizeof buf);
        if (n <= 0) return;
        answer.append(buf, static_cast<std::size_t>(n));
    }
    auto at = answer.find("rgb:");
    if (at == std::string::npos || at + 14 > answer.size()) return;
    auto channel = [&](std::size_t i) { return std::strtol(answer.substr(at + 4 + i * 5, 2).c_str(), nullptr, 16); };
    ui::set_light(channel(0) * 3 + channel(1) * 6 + channel(2) > 1275);
}

}  // namespace

Terminal::Terminal() {
    if (tcgetattr(STDIN_FILENO, &original) != 0) throw std::runtime_error("the terminal can't be controlled");
    if (wake_pipe[0] < 0) {
        if (pipe(wake_pipe) != 0) throw std::runtime_error("cannot create a pipe");
        for (int fd : wake_pipe) {
            fcntl(fd, F_SETFL, O_NONBLOCK);
            fcntl(fd, F_SETFD, FD_CLOEXEC);
        }
    }
    quit = false;
    std::signal(SIGWINCH, on_wake);
    for (int s : {SIGINT, SIGTERM, SIGHUP}) std::signal(s, on_quit);
    for (int s : {SIGSEGV, SIGABRT, SIGBUS, SIGFPE, SIGILL}) std::signal(s, on_crash);
    activate();
    detect_background();
}

Terminal::~Terminal() {
    restore();
    for (int s : {SIGWINCH, SIGINT, SIGTERM, SIGHUP, SIGSEGV, SIGABRT, SIGBUS, SIGFPE, SIGILL}) std::signal(s, SIG_DFL);
}

Size Terminal::size() const {
    winsize w{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) != 0 || w.ws_col == 0) return {};
    return {w.ws_col, w.ws_row};
}

std::vector<std::string> Terminal::wait(int ms) {
    pollfd p[2] = {{STDIN_FILENO, POLLIN, 0}, {wake_pipe[0], POLLIN, 0}};
    if (poll(p, 2, ms) <= 0) return {};
    char buf[1024];
    if (p[1].revents)
        while (read(wake_pipe[0], buf, sizeof buf) > 0) {
        }
    if (!p[0].revents) return {};
    auto n = read(STDIN_FILENO, buf, sizeof buf);
    if (n <= 0) {
        quit = n == 0 || errno != EINTR;  // the terminal is gone
        return {};
    }
    return parse_keys({buf, static_cast<std::size_t>(n)});
}

void Terminal::draw(const std::vector<std::string>& lines) {
    auto now = size();
    std::string out = "\x1b[?2026h";  // terminals that know it show the frame at once
    if (now.columns != shown_size_.columns || now.rows != shown_size_.rows) {
        shown_.clear();
        shown_size_ = now;
        out += "\x1b[2J";
    }
    shown_.resize(lines.size(), "\x01");
    bool changed = false;
    for (std::size_t i = 0; i < lines.size() && i < static_cast<std::size_t>(now.rows); ++i) {
        if (shown_[i] == lines[i]) continue;
        changed = true;
        shown_[i] = lines[i];
        out += "\x1b[" + std::to_string(i + 1) + ";1H" + lines[i] + "\x1b[K";
    }
    if (changed) write_all(out + "\x1b[?2026l");
}

bool Terminal::should_quit() const { return quit; }
void Terminal::wake() { on_wake(0); }
void Terminal::suspend() { restore(); }
void Terminal::resume() {
    shown_size_ = {0, 0};
    activate();
}

std::vector<std::string> parse_keys(std::string_view s) {
    std::vector<std::string> out;
    static constexpr struct {
        std::string_view bytes, name;
    } sequences[] = {{"[A", "up"},      {"[B", "down"},    {"[C", "right"},  {"[D", "left"},   {"OA", "up"},      {"OB", "down"},  {"OC", "right"},
                     {"OD", "left"},    {"[H", "home"},    {"[F", "end"},    {"OH", "home"},   {"OF", "end"},     {"[1~", "home"}, {"[4~", "end"},
                     {"[7~", "home"},   {"[8~", "end"},    {"[5~", "pgup"},  {"[6~", "pgdn"},  {"[Z", "shift+tab"}, {"[3~", "delete"}};
    while (!s.empty()) {
        auto c = static_cast<unsigned char>(s[0]);
        if (c == 0x1b) {
            s.remove_prefix(1);
            if (s.empty() || s[0] == '\x1b') {
                out.push_back("esc");
                continue;
            }
            bool known = false;
            for (auto& q : sequences)
                if (s.starts_with(q.bytes)) {
                    out.emplace_back(q.name);
                    s.remove_prefix(q.bytes.size());
                    known = true;
                    break;
                }
            if (known) continue;
            // An unknown sequence: skip it whole, so its letters aren't keys.
            if (s[0] == '[' || s[0] == 'O') {
                std::size_t n = 1;
                while (n < s.size() && (s[n] < '@' || s[n] > '~')) ++n;
                s.remove_prefix(std::min(n + 1, s.size()));
            } else {
                s.remove_prefix(1);
            }
            continue;
        }
        if (c == '\r' || c == '\n') out.push_back("enter");
        else if (c == '\t') out.push_back("tab");
        else if (c == 127 || c == 8) out.push_back("backspace");
        else if (c < 32) out.push_back(std::string("ctrl+") + static_cast<char>(c + 'a' - 1));
        else {
            std::size_t n = c < 0x80 ? 1 : c >> 5 == 6 ? 2 : c >> 4 == 14 ? 3 : 4;
            n = std::min(n, s.size());
            out.emplace_back(s.substr(0, n));
            s.remove_prefix(n);
            continue;
        }
        s.remove_prefix(1);
    }
    return out;
}

}  // namespace cppling::tui
