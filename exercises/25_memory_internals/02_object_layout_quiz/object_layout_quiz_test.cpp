#include "object_layout_quiz.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <cstring>
#include <memory>
#include <set>
#include <vector>

static_assert(sizeof(void*) == 8 && sizeof(int) == 4, "this quiz is about 64-bit machines");

namespace {
bool right(int your_answer, int measured) { return your_answer == measured; }

int different_vtables(const std::vector<Circle>& circles) {
    std::set<const void*> tables;
    for (const auto& c : circles) {
        const void* first_word = nullptr;
        std::memcpy(&first_word, static_cast<const void*>(&c), sizeof first_word);  // where Linux and macOS keep the vptr
        tables.insert(first_word);
    }
    return static_cast<int>(tables.size());
}
}  // namespace

TEST_CASE("functions and vtables") {
    CHECK_MESSAGE(right(question_1, int(sizeof(Point))), "question 1: wrong. Does an object carry its functions with it?");
    CHECK_MESSAGE(right(question_2, int(sizeof(Shape))), "question 2: wrong. Shape has three virtual functions. How many hidden pointers does that make?");
    CHECK_MESSAGE(right(question_3, int(sizeof(Circle))), "question 3: wrong. A Circle is a Shape plus an int. Remember the padding at the end");
    CHECK_MESSAGE(right(question_4, different_vtables(std::vector<Circle>(1000))), "question 4: wrong. Does a vtable belong to an object, or to a class?");
}

TEST_CASE("several base classes") {
    CHECK_MESSAGE(right(question_5, int(sizeof(File))), "question 5: wrong. Draw both base objects, each with everything it contains");
    File f;
    auto* start = reinterpret_cast<std::byte*>(&f);
    auto* writable = reinterpret_cast<std::byte*>(static_cast<Writable*>(&f));
    CHECK_MESSAGE(right(question_6, int(writable - start)), "question 6: wrong. The Writable part can't start before the Readable part ends");
}

TEST_CASE("empty classes") {
    CHECK_MESSAGE(right(question_7, int(sizeof(Log))), "question 7: wrong. Two objects in an array need two different addresses");
    CHECK_MESSAGE(right(question_8, int(sizeof(ServerWithMember))), "question 8: wrong. An ordinary member needs an address of its own, and the int must be aligned");
    CHECK_MESSAGE(right(question_9, int(sizeof(ServerWithBase))), "question 9: wrong. Read the paragraph about empty base classes again");
    CHECK_MESSAGE(right(question_10, int(sizeof(ServerWithAttribute))), "question 10: wrong. What does the attribute allow?");
}

TEST_CASE("deleters inside a unique_ptr") {
    CHECK_MESSAGE(right(question_11, int(sizeof(std::unique_ptr<int>))), "question 11: wrong. The standard deleter has no members");
    CHECK_MESSAGE(right(question_12, int(sizeof(std::unique_ptr<int, FreeWithFunctionPointer>))), "question 12: wrong. What must this object remember besides the pointer?");
}
