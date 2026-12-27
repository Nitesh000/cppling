#include "robot_vacuum.hpp"

#include <doctest/doctest.h>

#include <string>

static void check_robot(const std::string& floor, const std::string& commands, const std::string& expected) {
    CAPTURE(floor);
    CAPTURE(commands);
    CHECK(run_robot(floor, commands) == expected);
}

TEST_CASE("count_dirty counts the # tiles") {
    CHECK(count_dirty("####") == 4);
    CHECK(count_dirty(".#.##") == 3);
    CHECK(count_dirty("...") == 0);
}

TEST_CASE("without commands the floor stays as it is") { check_robot("##.#", "", "##.#"); }

TEST_CASE("the robot starts on the first tile") { check_robot("####", "C", ".###"); }

TEST_CASE("the robot walks to the right and back") {
    check_robot("####", "RC", "#.##");
    check_robot("####", "RRCLC", "#..#");
}

TEST_CASE("moving alone cleans nothing") { check_robot("####", "RRL", "####"); }

TEST_CASE("cleaning a clean tile leaves it clean") { check_robot(".###", "CC", ".###"); }

TEST_CASE("the wall on the left stops the robot") { check_robot("###", "LLRC", "#.#"); }

TEST_CASE("the wall on the right stops the robot") {
    check_robot("###", "RRRRRC", "##.");
    check_robot("###", "RRRRRLC", "#.#");
    check_robot("#", "RC", ".");
}

TEST_CASE("Q switches the robot off") {
    check_robot("####", "CRQC", ".###");
    check_robot("####", "3QC", "####");
}

TEST_CASE("a number repeats the next command") {
    check_robot("#####", "C2RC", ".#.##");
    check_robot("#####", "4RC2LC", "##.#.");
}

TEST_CASE("a number counts for one command only") { check_robot("######", "2RRC", "###.##"); }

TEST_CASE("repeated steps stop at the wall as well") { check_robot("###", "9RC9LC", ".#."); }

TEST_CASE("of two numbers the last one counts") { check_robot("#######", "35RC", "#####.#"); }

TEST_CASE("unknown commands are ignored") { check_robot("###", "x R?C", "#.#"); }

TEST_CASE("an unknown command uses up a waiting number") { check_robot("#####", "3xRC", "#.###"); }

TEST_CASE("0 and 1 are unknown commands") {
    check_robot("###", "0RC", "#.#");
    check_robot("#####", "31RC", "#.###");
}

TEST_CASE("the whole corridor can be cleaned") {
    CHECK(count_dirty(run_robot("######", "CRCRCRCRCRC")) == 0);
}
