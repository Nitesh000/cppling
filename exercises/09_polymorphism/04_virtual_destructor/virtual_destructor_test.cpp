#include "virtual_destructor.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <string>
#include <type_traits>
#include <utility>

TEST_CASE("lines are passed on in portions") {
    std::string out;
    BufferedSink sink(std::make_unique<StringSink>(out), 3);
    sink.write("a");
    sink.write("b");
    CHECK(out == "");
    sink.write("c");
    CHECK(out == "a\nb\nc\n");
}

TEST_CASE("a Sink can be deleted through a pointer to the interface") {
    REQUIRE_MESSAGE(std::has_virtual_destructor_v<Sink>,
                    "unique_ptr<Sink> only knows ~Sink(). How should it find the destructor of the real object?");
}

TEST_CASE("the rest is written at the end") {
    std::string out;
    {
        std::unique_ptr<Sink> sink = std::make_unique<BufferedSink>(std::make_unique<StringSink>(out), 3);
        for (const char* l : {"1", "2", "3", "4"}) sink->write(l);
        CHECK(out == "1\n2\n3\n");
    }
    CHECK_MESSAGE(out == "1\n2\n3\n4\n", "the destructor of BufferedSink should have written the last line");
}

TEST_CASE("buffers can be stacked") {
    std::string out;
    {
        std::unique_ptr<Sink> sink = std::make_unique<StringSink>(out);
        sink = std::make_unique<BufferedSink>(std::move(sink), 2);
        sink = std::make_unique<BufferedSink>(std::move(sink), 5);
        for (const char* l : {"1", "2", "3"}) sink->write(l);
        CHECK(out == "");
    }
    CHECK(out == "1\n2\n3\n");
}
