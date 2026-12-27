// command_undo: solution

#pragma once

#include <cstddef>
#include <iterator>
#include <memory>
#include <string>
#include <utility>
#include <vector>

struct Command {
    virtual ~Command() = default;
    virtual void apply(std::string& text) = 0;
    virtual void revert(std::string& text) = 0;
    // `next` was just applied after this command. Take it over, if possible.
    virtual bool absorb(const Command& next) {
        (void)next;
        return false;
    }
};

class Insert : public Command {
public:
    Insert(std::size_t at, std::string what) : at_(at), what_(std::move(what)) {}

    void apply(std::string& text) override { text.insert(at_, what_); }
    void revert(std::string& text) override { text.erase(at_, what_.size()); }

    // Only text that continues exactly where this one ended, and not after a
    // space, so that every word is a step of its own.
    bool absorb(const Command& next) override {
        auto* n = dynamic_cast<const Insert*>(&next);
        if (!n || n->at_ != at_ + what_.size() || what_.ends_with(' ')) return false;
        what_ += n->what_;
        return true;
    }

private:
    std::size_t at_;
    std::string what_;
};

class Erase : public Command {
public:
    Erase(std::size_t at, std::size_t count) : at_(at), count_(count) {}

    void apply(std::string& text) override {
        // The way back needs the lost text itself, not only its length. substr
        // stops at the end of the text, so `removed_` knows how much it was.
        removed_ = text.substr(at_, count_);
        text.erase(at_, count_);
    }

    void revert(std::string& text) override { text.insert(at_, removed_); }

private:
    std::size_t at_;
    std::size_t count_;
    std::string removed_;
};

// One vector and a position are simpler than two stacks: undo and redo only
// move the position. The alternative without commands is the MEMENTO pattern:
// keep a copy of the whole state for every step. It is easier to get right, and
// good when states are small or share memory (see snapshot_sharing).
class History {
public:
    explicit History(std::string& text, std::size_t limit = 100) : text_(text), limit_(limit) {}

    void run(std::unique_ptr<Command> command) {
        // First the step that can fail. If it throws, nothing below happened.
        command->apply(text_);

        steps_.erase(steps_.begin() + static_cast<std::ptrdiff_t>(done_), steps_.end());
        const bool merge = !after_undo_ && done_ > 0 && steps_.back()->absorb(*command);
        after_undo_ = false;
        if (merge) return;

        steps_.push_back(std::move(command));
        ++done_;
        // Erasing at the front of a vector moves the other pointers. For a few
        // hundred steps nobody notices; a std::deque avoids it.
        if (steps_.size() > limit_) {
            steps_.erase(steps_.begin());
            --done_;
        }
    }

    bool undo() {
        if (done_ == 0) return false;
        steps_[--done_]->revert(text_);
        after_undo_ = true;
        return true;
    }

    bool redo() {
        if (done_ == steps_.size()) return false;
        steps_[done_++]->apply(text_);
        after_undo_ = false;
        return true;
    }

    std::size_t undo_steps() const { return done_; }
    std::size_t redo_steps() const { return steps_.size() - done_; }

private:
    std::string& text_;
    std::size_t limit_;
    std::vector<std::unique_ptr<Command>> steps_;
    std::size_t done_ = 0;  // steps_[0, done_) are applied
    bool after_undo_ = false;
};
