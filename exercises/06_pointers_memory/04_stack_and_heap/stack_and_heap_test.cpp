#include "stack_and_heap.hpp"

#include <doctest/doctest.h>

#include <cstddef>

TEST_CASE("make_box creates one box that stays alive") {
    const int before = Box::alive;
    Box* box = make_box(42);
    REQUIRE_MESSAGE(box != nullptr, "make_box returned nullptr instead of a new box");
    CHECK(box->value == 42);
    CHECK_MESSAGE(Box::alive == before + 1, "exactly one new box should exist");
    delete box;
}

TEST_CASE("each call makes another box") {
    Box* a = make_box(1);
    Box* b = make_box(2);
    REQUIRE(a != nullptr);
    REQUIRE(b != nullptr);
    CHECK(a != b);
    CHECK(a->value == 1);
    CHECK(b->value == 2);
    delete a;
    delete b;
}

TEST_CASE("destroy_box destroys the box and clears the pointer") {
    const int before = Box::alive;
    Box* box = new Box(7);
    Box* const address = box;
    destroy_box(box);
    const int after = Box::alive;
    const bool cleared = box == nullptr;
    if (after != before) delete address;  // clean up after an unfinished solution
    CHECK_MESSAGE(after == before, "the box still exists");
    CHECK_MESSAGE(cleared, "the caller's pointer still holds the old address");
}

TEST_CASE("destroying nothing is allowed") {
    Box* box = nullptr;
    destroy_box(box);
    CHECK(box == nullptr);
}

TEST_CASE("make_row creates boxes numbered from 1") {
    const int before = Box::alive;
    Box* row = make_row(4);
    REQUIRE_MESSAGE(row != nullptr, "make_row returned nullptr instead of a new row");
    CHECK(Box::alive == before + 4);
    for (std::size_t i = 0; i < 4; ++i) {
        CAPTURE(i);
        CHECK(row[i].value == static_cast<int>(i) + 1);
    }
    delete[] row;
    CHECK(Box::alive == before);
}

TEST_CASE("grow_row keeps the values and adds zeros") {
    const int before = Box::alive;
    Box* row = new Box[2];
    row[0].value = 10;
    row[1].value = 20;

    Box* longer = grow_row(row, 2, 5);
    if (longer == nullptr) delete[] row;  // clean up after an unfinished solution
    REQUIRE_MESSAGE(longer != nullptr, "grow_row returned nullptr instead of a new row");
    CHECK(longer[0].value == 10);
    CHECK(longer[1].value == 20);
    CHECK(longer[2].value == 0);
    CHECK(longer[4].value == 0);
    CHECK_MESSAGE(Box::alive == before + 5, "only the 5 boxes of the new row should exist. Was the old row destroyed?");
    delete[] longer;
    CHECK(Box::alive == before);
}

TEST_CASE("a row can grow again and again without leaving boxes behind") {
    const int before = Box::alive;
    Box* row = new Box[1];
    row[0].value = 77;
    for (std::size_t size = 1; size < 20; ++size) {
        Box* longer = grow_row(row, size, size + 1);
        if (longer == nullptr) delete[] row;
        REQUIRE(longer != nullptr);
        row = longer;
    }
    CHECK(row[0].value == 77);
    CHECK(Box::alive == before + 20);
    delete[] row;
}
