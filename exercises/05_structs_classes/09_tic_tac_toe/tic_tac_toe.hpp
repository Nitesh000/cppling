// tic_tac_toe: Checkpoint: tic-tac-toe
//
// Checkpoint! You build a class that knows the rules of a game. Two players, X
// and O, take turns and put their mark on a board of 3 x 3 squares. Whoever has
// three in a row (across, down or diagonal) wins.
//
//     X O .        row 0         The squares are numbered (row, column),
//     . X O        row 1         both from 0 to 2. X always begins.
//     . . X        row 2         Here X has won.
//
// A good class makes wrong states impossible. No code outside should be able to
// put two X in one move, overwrite a mark, or play on after the end. So the
// board is private, and the only way to change it is `play`.
//
// YOUR TASK: complete the class. You decide which private members it needs. An
// idea for the squares: `std::array<std::array<Mark, 3>, 3> squares_{};`
//
//   - play:      puts the mark of the next player on the square. Returns false
//                and changes nothing when the square doesn't exist or is taken, or
//                when the game is over.
//   - at:        the mark on a square of the board.
//   - next:      whose turn it is. `Mark::none` when the game is over.
//   - winner:    Mark::none as long as nobody has won.
//   - over:      true when somebody has won or the board is full.
//   - replay:    a new game in which these moves were played, one after the
//                other. Moves that aren't allowed are skipped.
//   - <<:        three lines such as "XO.", each with '\n' at the end.
//   - ==:        two games are equal when their boards look the same.
//
// Think about which methods deserve a `const`: the tests use const games.
//
// Check it:  ./cppling check tic_tac_toe
// Stuck?     ./cppling hint tic_tac_toe

#pragma once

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
        // TODO
        return row == column;
    }

    // The square must exist.
    Mark at(int row, int column) const {
        // TODO
        return row == column ? Mark::o : Mark::x;
    }

    Mark next() const {
        // TODO
        return Mark::none;
    }

    Mark winner() const {
        // TODO
        return Mark::o;
    }

    bool over() const {
        // TODO
        return true;
    }

    static Game replay(const std::vector<Move>& moves) {
        Game game;
        // TODO
        if (moves.empty()) game.play(0, 0);
        return game;
    }

    friend std::ostream& operator<<(std::ostream& out, const Game& game) {
        // TODO
        return out << "TODO " << game.over();
    }

    friend bool operator==(const Game& a, const Game& b) {
        // TODO
        return &a == &b;
    }

private:
    // TODO: your members
};
