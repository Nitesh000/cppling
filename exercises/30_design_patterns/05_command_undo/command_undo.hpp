// command_undo: Undo and redo
//
// How does an editor undo things? It doesn't store actions as function calls,
// which are gone once they ran, but as OBJECTS. That is the COMMAND pattern: a
// command knows how to do one change and how to take it back.
//
//          undo <--              --> redo
//     [insert "He"] [insert "y"] | [erase 1]
//                                ^ you are here
//
// All commands left of the mark were applied. Undo moves the mark to the left,
// redo to the right. A NEW change after an undo throws away everything on the
// right: that future never happened. The same idea is behind database
// migrations, macros and job queues.
//
// A command has to remember what it needs for the way back. `Insert` is done
// for you. Think about what `Erase` has to keep.
//
// YOUR TASK:
//   - Erase: removes up to `count` characters from `at`. There may be fewer
//     left in the text, but `at` itself is never behind the end
//   - History: `run` applies a command and remembers it. `undo` and `redo`
//     return false if there is nothing to do
//   - merging: before remembering a new command, `run` asks the last applied one
//     with `absorb`. If that says true, the two are one step from now on. This
//     way a typed word is undone at once and not letter by letter. Directly
//     after an undo nothing is merged
//   - at most `limit` steps are kept; the oldest is forgotten first
//
// Check it:  ./cppling check command_undo
// Stuck?     ./cppling hint command_undo

#pragma once

#include <cstddef>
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
    Erase(std::size_t at, std::size_t count) {
        // TODO
    }

    void apply(std::string& text) override {
        // TODO
    }

    void revert(std::string& text) override {
        // TODO
    }

private:
    // TODO
};

class History {
public:
    explicit History(std::string& text, std::size_t limit = 100) : text_(text) {
        // TODO
    }

    void run(std::unique_ptr<Command> command) {
        // TODO
    }

    bool undo() {
        // TODO
        return false;
    }

    bool redo() {
        // TODO
        return false;
    }

    // How many steps could be undone or redone now.
    std::size_t undo_steps() const { return 0; }
    std::size_t redo_steps() const { return 0; }

private:
    std::string& text_;
    // TODO
};
