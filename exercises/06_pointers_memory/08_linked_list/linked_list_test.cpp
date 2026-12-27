#include "linked_list.hpp"

#include <doctest/doctest.h>

#include <initializer_list>
#include <string>

namespace {

std::string show(const List& list) {
    std::string text;
    for (int v : list.values()) text += std::to_string(v) + " ";
    return text;
}

void fill(List& list, std::initializer_list<int> values) {
    for (int v : values) list.push_back(v);
}

}  // namespace

TEST_CASE("a new list is empty") {
    const List list;
    CHECK(list.size() == 0);
    CHECK(show(list) == "");
}

TEST_CASE("push_front adds at the start") {
    List list;
    list.push_front(9);
    list.push_front(7);
    list.push_front(3);
    CHECK(show(list) == "3 7 9 ");
    CHECK(list.size() == 3);
}

TEST_CASE("push_back adds at the end, also to an empty list") {
    List list;
    list.push_back(3);
    CHECK(show(list) == "3 ");
    list.push_back(7);
    list.push_back(9);
    CHECK(show(list) == "3 7 9 ");
    list.push_front(1);
    CHECK(show(list) == "1 3 7 9 ");
}

TEST_CASE("a list that disappears deletes all its nodes") {
    const int before = Node::alive;
    {
        List list;
        for (int i = 0; i < 100; ++i) list.push_front(i);
        CHECK_MESSAGE(Node::alive == before + 100, "100 values need 100 nodes");
    }
    CHECK_MESSAGE(Node::alive == before, "some nodes outlived their list");
}

TEST_CASE("find returns the first node with the value") {
    List list;
    fill(list, {5, 6, 5, 8});
    const Node* node = list.find(5);
    REQUIRE(node != nullptr);
    CHECK(node->value == 5);
    REQUIRE(node->next != nullptr);
    CHECK(node->next->value == 6);
    REQUIRE(list.find(8) != nullptr);
    CHECK(list.find(8)->next == nullptr);
}

TEST_CASE("find returns nullptr when the value isn't there") {
    List list;
    CHECK(list.find(1) == nullptr);
    fill(list, {5, 6});
    CHECK(list.find(1) == nullptr);
}

TEST_CASE("remove works at the start, in the middle and at the end") {
    List list;
    fill(list, {1, 2, 3, 4});
    CHECK(list.remove(1));
    CHECK(show(list) == "2 3 4 ");
    CHECK(list.remove(3));
    CHECK(show(list) == "2 4 ");
    CHECK(list.remove(4));
    CHECK(show(list) == "2 ");
    CHECK(list.remove(2));
    CHECK(show(list) == "");
    CHECK_FALSE(list.remove(2));
}

TEST_CASE("remove takes only the first of equal values") {
    List list;
    fill(list, {5, 7, 5});
    CHECK(list.remove(5));
    CHECK(show(list) == "7 5 ");
    CHECK_FALSE(list.remove(99));
    CHECK(show(list) == "7 5 ");
}

TEST_CASE("remove deletes the node") {
    const int before = Node::alive;
    List list;
    fill(list, {1, 2, 3});
    CHECK(list.remove(2));
    CHECK_MESSAGE(Node::alive == before + 2, "3 nodes, one removed: 2 should exist");
}

TEST_CASE("the list still works after the last node was removed") {
    List list;
    fill(list, {1, 2});
    list.remove(2);
    list.push_back(3);
    CHECK(show(list) == "1 3 ");
}

TEST_CASE("reverse turns the list around") {
    List list;
    fill(list, {3, 7, 9});
    list.reverse();
    CHECK(show(list) == "9 7 3 ");
    list.push_back(1);
    CHECK(show(list) == "9 7 3 1 ");
}

TEST_CASE("reverse keeps the same nodes") {
    List list;
    fill(list, {3, 7, 9});
    const Node* seven = list.find(7);
    const Node* nine = list.find(9);
    const int before = Node::alive;
    list.reverse();
    CHECK(Node::alive == before);
    REQUIRE(nine != nullptr);
    CHECK_MESSAGE(list.find(9) == nine, "the value 9 is now in another node");
    CHECK_MESSAGE(nine->next == seven, "the node with 9 should now lead to the node with 7");
}

TEST_CASE("very short lists can be reversed") {
    List list;
    list.reverse();
    CHECK(show(list) == "");
    list.push_back(1);
    list.reverse();
    CHECK(show(list) == "1 ");
}
