// tic_tac_toe: solution

#pragma once

#include <array>
#include <cstddef>
#include <ostream>
#include <vector>

enum class Mark { none, x, o };

struct Move {
    int row = 0;
    int column = 0;
};

class Game {
public:
    bool play(int row, int column) {
        // All refusals come first, in one place. `exists` must be asked before
        // `at`: && and || stop as soon as the answer is known.
        if (over() || !exists(row, column) || at(row, column) != Mark::none) return false;
        const Mark mark = next();
        squares_[static_cast<std::size_t>(row)][static_cast<std::size_t>(column)] = mark;
        return true;
    }

    Mark at(int row, int column) const { return squares_[static_cast<std::size_t>(row)][static_cast<std::size_t>(column)]; }

    // The turn follows from the number of marks, so it isn't stored. A value that
    // is stored twice can disagree with itself. Storing it would be fine too,
    // but then play() has to keep both in step.
    Mark next() const {
        if (over()) return Mark::none;
        return marks() % 2 == 0 ? Mark::x : Mark::o;
    }

    Mark winner() const {
        for (int i = 0; i < 3; ++i) {
            if (const Mark m = line(at(i, 0), at(i, 1), at(i, 2)); m != Mark::none) return m;
            if (const Mark m = line(at(0, i), at(1, i), at(2, i)); m != Mark::none) return m;
        }
        if (const Mark m = line(at(0, 0), at(1, 1), at(2, 2)); m != Mark::none) return m;
        return line(at(0, 2), at(1, 1), at(2, 0));
    }

    bool over() const { return winner() != Mark::none || marks() == 9; }

    // A static method that creates an object is called a factory. It uses the
    // public rules, so it can't create an impossible game.
    static Game replay(const std::vector<Move>& moves) {
        Game game;
        for (const Move& move : moves) game.play(move.row, move.column);
        return game;
    }

    friend std::ostream& operator<<(std::ostream& out, const Game& game) {
        for (const auto& row : game.squares_) {
            for (const Mark mark : row) out << symbol(mark);
            out << '\n';
        }
        return out;
    }

    // The only member is the board, and std::array knows ==.
    friend bool operator==(const Game& a, const Game& b) = default;

private:
    static bool exists(int row, int column) { return row >= 0 && row < 3 && column >= 0 && column < 3; }

    // The mark that fills the whole line, or none.
    static Mark line(Mark a, Mark b, Mark c) { return a == b && b == c ? a : Mark::none; }

    static char symbol(Mark mark) {
        switch (mark) {
            case Mark::x: return 'X';
            case Mark::o: return 'O';
            case Mark::none: break;
        }
        return '.';
    }

    int marks() const {
        int count = 0;
        for (const auto& row : squares_) {
            for (const Mark mark : row) count += mark == Mark::none ? 0 : 1;
        }
        return count;
    }

    // {} fills it with the first enum value: Mark::none, which is 0.
    std::array<std::array<Mark, 3>, 3> squares_{};
};
