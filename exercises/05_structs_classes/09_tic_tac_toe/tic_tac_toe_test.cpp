#include "tic_tac_toe.hpp"

#include <doctest/doctest.h>

#include <initializer_list>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string printed(const Game& game) {
    std::ostringstream out;
    out << game;
    return out.str();
}

std::string name(Mark mark) {
    if (mark == Mark::x) return "x";
    if (mark == Mark::o) return "o";
    return "none";
}

}  // namespace

TEST_CASE("a new game is empty, and X begins") {
    const Game game;
    for (int row = 0; row < 3; ++row) {
        for (int column = 0; column < 3; ++column) {
            CAPTURE(row);
            CAPTURE(column);
            CHECK(name(game.at(row, column)) == "none");
        }
    }
    CHECK(name(game.next()) == "x");
    CHECK(name(game.winner()) == "none");
    CHECK_FALSE(game.over());
}

TEST_CASE("the players take turns") {
    Game game;
    CHECK(game.play(1, 1));
    CHECK(name(game.next()) == "o");
    CHECK(game.play(0, 2));
    CHECK(name(game.next()) == "x");
    CHECK(name(game.at(1, 1)) == "x");
    CHECK(name(game.at(0, 2)) == "o");
}

TEST_CASE("a taken square can't be used again, and the turn doesn't change") {
    Game game;
    game.play(1, 1);
    CHECK_FALSE(game.play(1, 1));
    CHECK(name(game.at(1, 1)) == "x");
    CHECK(name(game.next()) == "o");
}

TEST_CASE("squares outside the board are refused") {
    Game game;
    for (const Move move : {Move{-1, 0}, Move{0, -1}, Move{3, 0}, Move{0, 3}, Move{100, 100}}) {
        CAPTURE(move.row);
        CAPTURE(move.column);
        CHECK_FALSE(game.play(move.row, move.column));
    }
    CHECK(name(game.next()) == "x");
}

TEST_CASE("the game prints as three lines") {
    CHECK(printed(Game{}) == "...\n...\n...\n");
    CHECK(printed(Game::replay({{0, 0}, {0, 1}, {1, 1}, {1, 2}})) == "XO.\n.XO\n...\n");
}

TEST_CASE("three in a row win, for all eight lines") {
    const std::vector<std::vector<Move>> lines{
        {{0, 0}, {0, 1}, {0, 2}}, {{1, 0}, {1, 1}, {1, 2}}, {{2, 0}, {2, 1}, {2, 2}},  // across
        {{0, 0}, {1, 0}, {2, 0}}, {{0, 1}, {1, 1}, {2, 1}}, {{0, 2}, {1, 2}, {2, 2}},  // down
        {{0, 0}, {1, 1}, {2, 2}}, {{0, 2}, {1, 1}, {2, 0}},                            // diagonal
    };
    for (const auto& line : lines) {
        // O answers on two squares that aren't part of the line.
        std::vector<Move> others;
        for (int row = 0; row < 3; ++row) {
            for (int column = 0; column < 3; ++column) {
                bool part = false;
                for (const Move m : line) part = part || (m.row == row && m.column == column);
                if (!part && others.size() < 2) others.push_back({row, column});
            }
        }
        const Game game = Game::replay({line[0], others[0], line[1], others[1], line[2]});
        CAPTURE(printed(game));
        CHECK(name(game.winner()) == "x");
        CHECK(game.over());
        CHECK(name(game.next()) == "none");
    }
}

TEST_CASE("O can win too") {
    const Game game = Game::replay({{0, 0}, {1, 0}, {0, 1}, {1, 1}, {2, 2}, {1, 2}});
    CAPTURE(printed(game));
    CHECK(name(game.winner()) == "o");
}

TEST_CASE("two in a row and a mixed row are no win") {
    const Game game = Game::replay({{0, 0}, {0, 2}, {0, 1}});
    CAPTURE(printed(game));
    CHECK(name(game.winner()) == "none");
    CHECK_FALSE(game.over());
}

TEST_CASE("nobody can play after a win") {
    Game game = Game::replay({{0, 0}, {1, 0}, {0, 1}, {1, 1}, {0, 2}});
    const std::string before = printed(game);
    CHECK_FALSE(game.play(1, 2));
    CHECK(printed(game) == before);
    CHECK(name(game.winner()) == "x");
}

TEST_CASE("a full board without a winner is a draw") {
    const Game game = Game::replay({{0, 0}, {0, 1}, {0, 2}, {1, 1}, {1, 0}, {1, 2}, {2, 1}, {2, 0}, {2, 2}});
    CAPTURE(printed(game));
    CHECK(name(game.winner()) == "none");
    CHECK(game.over());
    CHECK(name(game.next()) == "none");
}

TEST_CASE("a win with the ninth move is a win, not a draw") {
    const Game game = Game::replay({{0, 0}, {0, 1}, {0, 2}, {1, 0}, {1, 1}, {1, 2}, {2, 1}, {2, 0}, {2, 2}});
    CAPTURE(printed(game));
    CHECK(name(game.winner()) == "x");
    CHECK(game.over());
}

TEST_CASE("replay skips moves that aren't allowed") {
    const Game game = Game::replay({{0, 0}, {0, 0}, {5, 5}, {1, 1}});
    CHECK(printed(game) == "X..\n.O.\n...\n");
}

TEST_CASE("games with the same board are equal, however they got there") {
    const Game a = Game::replay({{0, 0}, {1, 1}, {2, 0}});
    const Game b = Game::replay({{2, 0}, {1, 1}, {0, 0}});
    const Game c = Game::replay({{2, 0}, {1, 1}, {0, 1}});
    const bool same = a == b;
    const bool different = a != c;
    CHECK_MESSAGE(same, "the same marks on the same squares, in another order");
    CHECK_MESSAGE(different, "one mark is on another square");
}
