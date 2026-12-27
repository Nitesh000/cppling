// The terminal as a full-screen canvas: raw input, the alternate screen, and
// a promise that everything is put back, whatever way the program ends.
#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace cppling::tui {

struct Size {
    int columns = 80, rows = 24;
};

// Splits raw input into keys: "a", "é", "enter", "esc", "up", "pgdn",
// "ctrl+c", "backspace", "tab", "shift+tab"...
std::vector<std::string> parse_keys(std::string_view input);

class Terminal {
public:
    Terminal();
    ~Terminal();
    Terminal(const Terminal&) = delete;
    Terminal& operator=(const Terminal&) = delete;

    Size size() const;
    // Waits for keys, a changed size, a signal or wake(). An empty result
    // means that something else happened, or the time is over.
    std::vector<std::string> wait(int milliseconds);
    // Shows the lines, writing only those that changed.
    void draw(const std::vector<std::string>& lines);

    bool should_quit() const;  // somebody asked the program to end
    void wake();               // from another thread

    void suspend();  // gives the normal screen back, for an editor
    void resume();

private:
    std::vector<std::string> shown_;
    Size shown_size_{0, 0};
};

}  // namespace cppling::tui
