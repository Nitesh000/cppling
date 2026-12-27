#include "tui/tui.hpp"

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <csignal>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <thread>
#include <utility>

#include "core/check.hpp"
#include "core/editor.hpp"
#include "core/process.hpp"
#include "tui/terminal.hpp"
#include "ui/logo.hpp"
#include "ui/render.hpp"
#include "ui/ui.hpp"

namespace cppling::tui {
namespace {

using std::string;
using Lines = std::vector<string>;

// Checks one exercise at a time in the background. A new request stops the
// check that is running, because its result is out of date.
class Checker {
public:
    Checker(const Course& c, std::function<void()> on_done) : c_(c), on_done_(std::move(on_done)), thread_([this] { work(); }) {}
    ~Checker() {
        {
            std::scoped_lock l(m_);
            stop_ = true;
            if (busy_) cancel_requested = true;
        }
        changed_.notify_all();
        thread_.join();
    }
    Checker(const Checker&) = delete;
    Checker& operator=(const Checker&) = delete;

    void request(const Exercise& e) {
        {
            std::scoped_lock l(m_);
            wanted_ = &e;
            result_.reset();
            if (busy_) cancel_requested = true;
        }
        changed_.notify_all();
    }
    // The newest result, once.
    std::optional<CheckResult> take() {
        std::scoped_lock l(m_);
        return std::exchange(result_, std::nullopt);
    }

private:
    void work() {
        std::unique_lock l(m_);
        while (true) {
            changed_.wait(l, [&] { return stop_ || wanted_; });
            if (stop_) return;
            const Exercise* e = std::exchange(wanted_, nullptr);
            cancel_requested = false;
            busy_ = true;
            l.unlock();
            CheckResult r;
            try {
                r = check(c_, *e);
            } catch (const std::exception& err) {
                r = {};
                r.summary = "This exercise couldn't be checked";
                r.detail = r.raw = err.what();
            }
            l.lock();
            busy_ = false;
            if (wanted_ || stop_ || cancel_requested) continue;
            result_ = std::move(r);
            on_done_();
        }
    }

    const Course& c_;
    std::function<void()> on_done_;
    std::mutex m_;
    std::condition_variable changed_;
    const Exercise* wanted_ = nullptr;
    std::optional<CheckResult> result_;
    bool busy_ = false, stop_ = false;
    std::thread thread_;
};

string keys(std::initializer_list<std::pair<const char*, const char*>> pairs) {
    string out;
    for (auto& [key, what] : pairs) out += (out.empty() ? "" : "  ") + ui::title(key) + " " + ui::dim(what);
    return out;
}

// Changes when any file of the exercise is saved.
string fingerprint(const fs::path& dir) {
    string out;
    std::error_code ec;
    for (fs::recursive_directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code gone;
        if (!it->is_regular_file(gone)) continue;
        // Editors create files such as .x.swp and 4913 while they save.
        auto ext = it->path().extension();
        if (ext != ".cpp" && ext != ".hpp" && ext != ".h" && ext != ".cc" && ext != ".cppm" && ext != ".txt" && ext != ".cmake" && ext != ".in" && ext != ".json") continue;
        auto size = it->file_size(gone);
        auto time = it->last_write_time(gone);
        if (!gone) out += it->path().string() + " " + std::to_string(size) + " " + std::to_string(std::chrono::duration_cast<std::chrono::nanoseconds>(time.time_since_epoch()).count()) + "\n";
    }
    return out;
}

class Dashboard {
public:
    Dashboard(const Course& c, State& s, std::function<void()> wake) : c_(c), s_(s), checker_(c, std::move(wake)) { focus(s_.current_exercise(c_)); }

    void resize(Size size) { size_ = size; }
    bool done() const { return done_; }
    bool running() const { return running_; }
    void key(const string& k);
    void tick();  // looks for saved files and finished checks
    Lines draw();
    void enter(const Exercise& e);
    void enter_current() { enter(s_.current_exercise(c_)); }

    // Set when the main loop should open an editor.
    std::optional<EditorCommand> editor;
    void say(string text) { flash_ = std::move(text); }

private:
    enum class Screen { home, work, help };
    enum class Pane { result, hints, solution, raw };

    std::vector<Exercise*> visible() const;
    Exercise* selected();
    void focus(const Exercise& e);
    void jump(int direction);
    void home_key(const string& k);
    void work_key(const string& k);
    void start_check();
    void next();
    void show(Pane p) {
        pane_ = p;
        scroll_ = 0;
    }
    void change(const std::function<void(State&)>& f) {
        try {
            s_.update(f);
        } catch (const std::exception& e) {
            flash_ = string("Your progress couldn't be saved: ") + e.what();
        }
    }

    Lines draw_home();
    Lines draw_work();
    Lines draw_help();
    Lines course_map(Exercise* selected, int columns, int rows);
    Lines details(const Exercise& e, int columns);
    string result_pane(int columns);

    const Course& c_;
    State& s_;
    Size size_;
    Screen screen_ = Screen::home, before_help_ = Screen::home;
    bool done_ = false;
    string flash_;

    // the map
    int cursor_ = 0;  // index into visible()
    string filter_;
    bool filtering_ = false;

    // the workbench
    const Exercise* e_ = nullptr;
    std::optional<CheckResult> result_;
    bool running_ = false;
    string files_;
    fs::file_time_type progress_time_{};
    Pane pane_ = Pane::result;
    int scroll_ = 0;
    enum class Question { none, solution, reset } question_ = Question::none;
    int earned_ = 0;
    unsigned spin_ = 0;

    Checker checker_;  // last, so it stops first
};

// ---- the state --------------------------------------------------------------

std::vector<Exercise*> Dashboard::visible() const {
    if (filter_.empty()) return c_.all;
    std::vector<Exercise*> out;
    auto q = ui::lower(filter_);
    for (auto* e : c_.all) {
        string text = e->id + " " + e->title + " " + e->kind + " " + e->chapter->title;
        for (auto& s : e->concepts) text += " " + s;
        if (ui::lower(text).contains(q)) out.push_back(e);
    }
    return out;
}

Exercise* Dashboard::selected() {
    auto v = visible();
    if (v.empty()) return nullptr;
    cursor_ = std::clamp(cursor_, 0, static_cast<int>(v.size()) - 1);
    return v[static_cast<std::size_t>(cursor_)];
}

void Dashboard::focus(const Exercise& e) {
    filter_.clear();
    cursor_ = e.number - 1;
}

void Dashboard::enter(const Exercise& e) {
    focus(e);
    screen_ = Screen::work;
    e_ = &e;
    result_.reset();
    show(Pane::result);
    question_ = Question::none;
    flash_.clear();
    earned_ = 0;
    change([&](State& s) {
        s.current = e.id;
        s.advanced = false;
    });
    start_check();
}

void Dashboard::start_check() {
    files_ = fingerprint(c_.root / e_->rel_dir());
    running_ = true;
    checker_.request(*e_);
}

void Dashboard::next() {
    if (auto* e = s_.next_unsolved(c_, e_); !e) flash_ = "Everything is solved. You finished the course!";
    else if (e == e_) flash_ = "This is the last unsolved one.";
    else enter(*e);
}

void Dashboard::tick() {
    ++spin_;
    if (auto r = checker_.take()) {
        running_ = false;
        result_ = std::move(r);
        if (result_->passed()) {
            if (!s_.solved(e_->id)) change([&](State& s) { earned_ = s.mark_solved(*e_); });
        } else if (!s_.solved(e_->id)) {
            change([&](State& s) { ++s.edit(e_->id).attempts; });
        }
    }
    if (screen_ == Screen::work && fingerprint(c_.root / e_->rel_dir()) != files_) {
        flash_.clear();
        show(Pane::result);
        start_check();
    }
    // A command in another terminal may have changed the progress.
    std::error_code ec;
    if (auto t = fs::last_write_time(s_.file, ec); !ec && t != progress_time_) {
        progress_time_ = t;
        s_.reload();
    }
}

void Dashboard::key(const string& k) {
    if (k == "ctrl+c") {
        done_ = true;
    } else if (screen_ == Screen::help) {
        if (k == "q") done_ = true;
        else screen_ = before_help_;
    } else if (screen_ == Screen::home) {
        home_key(k);
    } else {
        work_key(k);
    }
}

void Dashboard::home_key(const string& k) {
    flash_.clear();
    if (filtering_) {
        if (k == "enter") filtering_ = false;
        else if (k == "esc") {
            filtering_ = false;
            filter_.clear();
            focus(s_.current_exercise(c_));
        } else if (k == "backspace") {
            while (!filter_.empty() && (static_cast<unsigned char>(filter_.back()) >> 6) == 2) filter_.pop_back();
            if (!filter_.empty()) filter_.pop_back();
            cursor_ = 0;
        } else if (k == "up") --cursor_;
        else if (k == "down") ++cursor_;
        else if (k.size() == 1 || static_cast<unsigned char>(k[0]) >= 0x80) {
            filter_ += k;
            cursor_ = 0;
        }
    } else if (k == "q") done_ = true;
    else if (k == "?") {
        before_help_ = screen_;
        screen_ = Screen::help;
    } else if (k == "esc") {
        if (auto* e = selected()) focus(*e);
        else focus(s_.current_exercise(c_));
    } else if (k == "up" || k == "k") --cursor_;
    else if (k == "down" || k == "j") ++cursor_;
    else if (k == "right" || k == "l" || k == "tab" || k == "pgdn") jump(1);
    else if (k == "left" || k == "h" || k == "shift+tab" || k == "pgup") jump(-1);
    else if (k == "g" || k == "home") cursor_ = 0;
    else if (k == "G" || k == "end") cursor_ = static_cast<int>(c_.all.size());
    else if (k == "/") {
        filtering_ = true;
        filter_.clear();
        cursor_ = 0;
    } else if (k == "c") enter(s_.current_exercise(c_));
    else if (k == "n") {
        if (auto* e = s_.next_unsolved(c_, selected())) focus(*e);
    } else if (k == "enter" || k == " ") {
        if (auto* e = selected()) enter(*e);
    }
    selected();  // keeps the cursor inside the list
}

// To the first exercise of the next or the previous chapter.
void Dashboard::jump(int direction) {
    auto v = visible();
    auto* e = selected();
    if (!e) return;
    int n = static_cast<int>(v.size()), i = cursor_;
    auto chapter = [&](int k) { return v[static_cast<std::size_t>(k)]->chapter; };
    while (i >= 0 && i < n && chapter(i) == e->chapter) i += direction;
    if (i < 0 || i >= n) return;
    while (direction < 0 && i > 0 && chapter(i - 1) == chapter(i)) --i;
    cursor_ = i;
}

void Dashboard::work_key(const string& k) {
    if (question_ != Question::none) {
        auto q = std::exchange(question_, Question::none);
        if (k != "y" && k != "Y") return;
        if (q == Question::solution) {
            change([&](State& s) { s.edit(e_->id).peeked = true; });
            show(Pane::solution);
            return;
        }
        try {
            auto backup = reset_exercise(c_, *e_);
            change([&](State& s) { s.records.erase(e_->id); });
            enter(*e_);
            flash_ = "Back to the start. Your version is in " + fs::relative(backup, c_.root).string();
        } catch (const std::exception& err) {
            flash_ = err.what();
        }
        return;
    }
    flash_.clear();
    if (k == "q") done_ = true;
    else if (k == "?") {
        before_help_ = screen_;
        screen_ = Screen::help;
    } else if (k == "esc" && pane_ != Pane::result) show(Pane::result);
    else if (k == "esc" || k == "m") {
        focus(*e_);
        screen_ = Screen::home;
    } else if (k == "h") {
        int shown = s_.record(e_->id).hints;
        if ((pane_ == Pane::hints || shown == 0) && shown < static_cast<int>(e_->hints.size())) change([&](State& s) { ++s.edit(e_->id).hints; });
        show(Pane::hints);
    } else if (k == "s") {
        if (pane_ == Pane::solution) show(Pane::result);
        else if (s_.solved(e_->id) || s_.record(e_->id).peeked) show(Pane::solution);
        else question_ = Question::solution;
    } else if (k == "v") show(pane_ == Pane::raw ? Pane::result : Pane::raw);
    else if ((k == "enter" || k == " ") && result_ && result_->passed() && !running_) next();
    else if (k == "c" || k == "enter" || k == " ") {
        show(Pane::result);
        start_check();
    } else if (k == "r" || k == "R") question_ = Question::reset;
    else if (k == "n") next();
    else if (k == "]" || k == "right" || k == "l") {
        if (e_->number < static_cast<int>(c_.all.size())) enter(*c_.all[static_cast<std::size_t>(e_->number)]);
    } else if (k == "[" || k == "left" || k == "p") {
        if (e_->number > 1) enter(*c_.all[static_cast<std::size_t>(e_->number - 2)]);
    } else if (k == "e" || k == "o") {
        int line = 0;
        if (result_ && !result_->passed() && !result_->problems.empty() && result_->problems[0].file == e_->main_file()) line = result_->problems[0].line;
        editor = editor_command(c_.root / e_->main_file(), line);
        if (!editor) flash_ = "Set CPPLING_EDITOR (for example to \"code\") to open files from here.";
        else if (!editor->takes_over) flash_ = "Opening " + e_->main_file();
    } else if (k == "down" || k == "j") ++scroll_;
    else if (k == "up" || k == "k") --scroll_;
    else if (k == "pgdn" || k == "ctrl+d") scroll_ += size_.rows / 2;
    else if (k == "pgup" || k == "ctrl+u") scroll_ -= size_.rows / 2;
    else if (k == "g" || k == "home") scroll_ = 0;
}

// ---- drawing ----------------------------------------------------------------

Lines Dashboard::draw() {
    if (size_.columns < 60 || size_.rows < 16) {
        Lines out(static_cast<std::size_t>(std::max(1, size_.rows)));
        out[0] = ui::cut("Please make this window a little bigger.", size_.columns);
        return out;
    }
    auto out = screen_ == Screen::home ? draw_home() : screen_ == Screen::help ? draw_help() : draw_work();
    out.resize(static_cast<std::size_t>(size_.rows));
    for (auto& l : out) l = ui::cut(l, size_.columns);
    return out;
}

Lines Dashboard::course_map(Exercise* selected, int columns, int rows) {
    std::map<const Chapter*, std::vector<Exercise*>> found;
    for (auto* e : visible()) found[e->chapter].push_back(e);
    auto& current = s_.current_exercise(c_);
    const int bar = columns >= 46 ? 8 : 5, name = columns - bar - 9;
    Lines out;
    int at = 0;
    string part;
    for (auto& ch : c_.chapters) {
        auto& list = found[ch.get()];
        if (list.empty()) continue;
        if (ch->part != part) out.push_back(ui::dim(ui::upper(part = ch->part)));
        bool open = !filter_.empty() || (selected && selected->chapter == ch.get());
        int done = s_.solved_in(*ch), total = static_cast<int>(ch->exercises.size());
        auto label = ui::pad(ch->title, name);
        label = open ? ui::title(label) : done == total ? ui::good(label) : label;
        out.push_back(" " + label + " " + ui::bar(done, total, bar) + " " + ui::dim(std::to_string(done) + "/" + std::to_string(total)));
        if (!open) continue;
        for (auto* e : list) {
            auto number = std::to_string(e->number);
            string text = string(4 - std::min<std::size_t>(3, number.size()), ' ') + number + " " + e->title + " ";
            text = ui::cut(text, columns - 5);
            if (e == selected) {
                at = static_cast<int>(out.size());
                text = ui::colors() == ui::Colors::none ? ">" + text.substr(1) : ui::reverse(text);
            }
            out.push_back("   " + ui::mark(s_, *e, &current) + text);
        }
    }
    if (out.empty()) out = {"", " " + ui::dim("Nothing matches \"" + filter_ + "\"")};
    if (int n = static_cast<int>(out.size()); n > rows) {
        int first = std::clamp(at - rows / 2, 0, n - rows);
        out = Lines(out.begin() + first, out.begin() + first + rows);
    }
    return out;
}

Lines Dashboard::details(const Exercise& e, int columns) {
    string out;
    for (auto& l : ui::wrap(e.title, columns)) out += ui::title(l) + "\n";
    out += ui::kind(e.kind) + "   " + ui::stars(e.level) + "   " + ui::dim(std::to_string(e.xp()) + " XP") + "\n\n";
    out += ui::bold("You'll practise") + "\n";
    for (auto& s : e.concepts) out += "  • " + s + "\n";
    out += "\n" + ui::bold("File") + "\n";
    if (auto file = e.main_file(); static_cast<int>(file.size()) + 2 <= columns) {
        out += "  " + ui::accent(file) + "\n";
    } else {  // break it at the folder
        out += "  " + ui::accent(e.rel_dir() + "/") + "\n    " + ui::accent(e.edit.front()) + "\n";
    }
    out += "\n";
    auto& r = s_.record(e.id);
    if (!r.solved.empty()) out += ui::good("✓ Solved on " + r.solved + " for " + std::to_string(r.xp) + " XP") + "\n\n";
    else if (r.attempts > 0) out += ui::warn("◐ In progress, " + ui::count(static_cast<std::size_t>(r.attempts), "check") + " so far") + "\n\n";
    out += ui::dim("About this chapter") + "\n" + ui::prose(e.chapter->summary, columns);
    return ui::split_lines(out);
}

Lines Dashboard::draw_home() {
    const int w = size_.columns, h = size_.rows;
    Lines out;
    if (h >= 32 && w >= 76) {
        out = ui::split_lines(ui::banner());
        for (auto& l : out) l = " " + l;
        out.push_back("");
        out.push_back(" " + ui::stats(c_, s_, w));
    } else {
        out.push_back(w >= 100 ? ui::title("cppling") + "  " + ui::stats(c_, s_, w - 9) : ui::stats(c_, s_, w - 1));
    }
    out.push_back("");
    const int body = h - static_cast<int>(out.size()) - 2;
    const int left = w >= 100 ? 52 : w * 54 / 100, right = w - left - 1;
    auto* sel = selected();
    auto map = course_map(sel, left - 1, body);
    auto info = ui::box(sel ? details(*sel, right - 4) : Lines{}, right, body);
    for (int i = 0; i < body; ++i) {
        auto k = static_cast<std::size_t>(i);
        out.push_back(ui::pad(k < map.size() ? map[k] : "", left) + info[k]);
    }
    out.push_back("");
    string foot;
    if (filtering_) foot = ui::accent("search: ") + filter_ + "█  " + keys({{"enter", "done"}, {"esc", "clear"}});
    else if (!flash_.empty()) foot = ui::warn(flash_);
    else if (!filter_.empty()) foot = ui::accent("search: ") + filter_ + "  " + keys({{"enter", "open"}, {"esc", "clear"}});
    else if (w >= 96) foot = keys({{"↑↓", "move"}, {"←→", "chapter"}, {"enter", "open"}, {"c", "continue"}, {"n", "next unsolved"}, {"/", "search"}, {"?", "help"}, {"q", "quit"}});
    else foot = keys({{"↑↓←→", "move"}, {"enter", "open"}, {"c", "continue"}, {"n", "next"}, {"/", "search"}, {"?", "help"}, {"q", "quit"}});
    out.push_back(" " + foot);
    return out;
}

string Dashboard::result_pane(int columns) {
    if (!result_) return ui::dim("The first check of a chapter may have to compile a library, so it can take a moment.");
    auto out = ui::result(c_, *e_, *result_, columns);
    if (!result_->passed()) return out;
    auto& ch = *e_->chapter;
    int done = s_.solved_in(ch), total = static_cast<int>(ch.exercises.size());
    out += "\n\n" + ch.title + " " + ui::bar(done, total, 20) + " " + std::to_string(done) + "/" + std::to_string(total);
    if (earned_ > 0) out += "  " + ui::warn("+" + std::to_string(earned_) + " XP");
    if (done == total) out += "\n" + ui::good("Chapter complete! 🎉");
    return out + "\n\n" + keys({{"n", "next exercise"}, {"s", "compare with our solution"}});
}

Lines Dashboard::draw_work() {
    const int w = size_.columns, h = size_.rows, columns = std::min(w - 2, 110);
    Lines out;
    if (h >= 28) {
        out.push_back(ui::stats(c_, s_, w - 1));
        out.push_back("");
    }
    for (auto& l : ui::split_lines(ui::header(c_, *e_))) out.push_back(l);
    out.push_back(ui::accent(e_->main_file()));
    out.push_back(ui::dim(ui::repeat("─", columns)));

    string content;
    int shown = s_.record(e_->id).hints;
    switch (pane_) {
        case Pane::hints:
            content = ui::hints(*e_, shown, columns);
            if (int left = static_cast<int>(e_->hints.size()) - shown; left > 0) content += "\n\n" + ui::dim("Press h for the next hint (" + std::to_string(left) + " left), esc for the result.");
            else content += "\n\n" + ui::dim("That was the last hint. Press esc for the result, s for our solution.");
            break;
        case Pane::solution:
            try {
                content = ui::solution(c_, *e_);
            } catch (const std::exception& err) {
                content = err.what();
            }
            break;
        case Pane::raw:
            content = ui::dim("Everything the tools printed") + "\n\n";
            if (result_)
                for (auto& l : ui::wrap(result_->raw, columns)) content += l + "\n";
            break;
        case Pane::result: content = result_pane(columns); break;
    }
    auto lines = ui::split_lines(content);
    const int total = static_cast<int>(lines.size()), body = h - static_cast<int>(out.size()) - 3;
    scroll_ = std::clamp(scroll_, 0, std::max(0, total - body));
    for (int i = 0; i < body; ++i) out.push_back(scroll_ + i < total ? lines[static_cast<std::size_t>(scroll_ + i)] : "");

    static constexpr const char* spinner[] = {"⠋", "⠙", "⠹", "⠸", "⠼", "⠴", "⠦", "⠧", "⠇", "⠏"};
    string more = total > body ? ui::dim("  ↑↓ scroll, " + std::to_string(std::min(100, (scroll_ + body) * 100 / total)) + "%") : "";
    string status = running_ ? ui::accent(string(spinner[spin_ % 10]) + " Checking…") + more : ui::dim("Watching: save the file to check it.") + more;
    if (question_ == Question::solution) status = ui::warn("Show the solution? You'd earn half the XP. ") + keys({{"y", "show it"}, {"any key", "keep trying"}});
    else if (question_ == Question::reset) status = ui::warn("Start this exercise over? A backup is kept. ") + keys({{"y", "reset"}, {"any key", "cancel"}});
    else if (!flash_.empty()) status = ui::warn(flash_);
    out.push_back("");
    out.push_back(status);
    if (w >= 104) out.push_back(keys({{"n", "next"}, {"h", "hint"}, {"e", "edit"}, {"s", "solution"}, {"c", "check"}, {"v", "raw output"}, {"r", "reset"}, {"←→", "browse"}, {"esc", "map"}, {"?", "help"}, {"q", "quit"}}));
    else out.push_back(keys({{"n", "next"}, {"h", "hint"}, {"e", "edit"}, {"s", "solution"}, {"r", "reset"}, {"esc", "map"}, {"?", "help"}, {"q", "quit"}}));
    return out;
}

Lines Dashboard::draw_help() {
    static constexpr struct {
        const char *key, *what;
    } rows[] = {{"", "On the map"},
                {"↑ ↓", "move between exercises"},
                {"← →", "move between chapters"},
                {"enter", "open the selected exercise"},
                {"c", "continue with your current exercise"},
                {"n", "find the next unsolved one"},
                {"/", "search titles, ids and concepts"},
                {"", ""},
                {"", "In an exercise (it is checked on every save)"},
                {"n", "next unsolved exercise"},
                {"h", "hint; press it again for the next one (each costs 2 XP)"},
                {"e", "open the file in your editor (CPPLING_EDITOR)"},
                {"s", "our solution; half the XP if you look before solving"},
                {"c", "check again"},
                {"v", "everything the compiler and the program printed"},
                {"r", "start over, with a backup of your version"},
                {"esc", "back to the map"},
                {"", ""},
                {"q", "quit; your progress is saved"}};
    Lines out;
    for (auto& r : rows) out.push_back(*r.key ? "  " + ui::title(ui::pad(r.key, 8)) + r.what : ui::bold(r.what));
    out.push_back("");
    out.push_back(ui::dim("Press any key to go back."));
    return out;
}

}  // namespace

int run(const Course& c, State& s, bool direct) {
    // The compiler is found in this thread, where an error can be reported.
    toolchain();
    {
        Terminal t;
        Dashboard d(c, s, [&t] { t.wake(); });
        d.resize(t.size());
        if (direct) d.enter_current();
        while (!d.done() && !t.should_quit()) {
            d.tick();
            d.resize(t.size());
            t.draw(d.draw());
            for (auto& k : t.wait(d.running() ? 100 : 250)) {
                if (k == "ctrl+z") {
                    t.suspend();
                    raise(SIGTSTP);
                    t.resume();
                    continue;
                }
                d.key(k);
                if (!d.editor) continue;
                auto cmd = std::move(*d.editor);
                d.editor.reset();
                if (cmd.takes_over) t.suspend();
                bool ok = run_editor(cmd);
                if (cmd.takes_over) t.resume();
                if (!ok) d.say("The editor '" + cmd.argv[0] + "' couldn't be started, or it reported an error.");
            }
        }
    }
    return 0;
}

string render(const Course& c, State& s, int columns, int rows, const std::vector<string>& keys) {
    std::mutex m;
    std::condition_variable woken;
    Dashboard d(c, s, [&] { woken.notify_all(); });
    d.resize({columns, rows});
    auto settle = [&] {
        do {
            std::unique_lock l(m);
            if (d.running()) woken.wait_for(l, std::chrono::milliseconds(50));
            d.tick();
        } while (d.running());
    };
    settle();
    for (auto& k : keys) {
        d.key(k);
        settle();
    }
    return ui::join_lines(d.draw()) + "\n";
}

}  // namespace cppling::tui
