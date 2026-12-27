#include "socket_raii.hpp"

#include <doctest/doctest.h>
#include <fcntl.h>
#include <sys/resource.h>

#include <algorithm>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>

namespace {
bool is_open(int fd) { return ::fcntl(fd, F_GETFD) != -1; }
int new_fd() { return ::socket(AF_INET, SOCK_STREAM, 0); }
}  // namespace

TEST_CASE("the destructor closes the descriptor") {
    int fd = new_fd();
    REQUIRE(is_open(fd));
    { Socket s(fd); }
    CHECK_MESSAGE(!is_open(fd), "the descriptor is still open after the Socket is gone");
}

TEST_CASE("a Socket cannot be copied, only moved") {
    CHECK_MESSAGE(!std::is_copy_constructible_v<Socket>, "with a copy, two objects would close the same descriptor");
    CHECK_MESSAGE(!std::is_copy_assignable_v<Socket>, "assigning a copy must be forbidden too");
    CHECK(std::is_nothrow_move_constructible_v<Socket>);
    CHECK(std::is_nothrow_move_assignable_v<Socket>);
}

TEST_CASE("moving hands over the descriptor") {
    int fd = new_fd();
    Socket a(fd);
    {
        Socket b(std::move(a));
        CHECK(b.fd() == fd);
        CHECK_MESSAGE(!a, "the old owner still thinks that it owns the descriptor");
        CHECK(is_open(fd));
    }
    CHECK(!is_open(fd));
}

TEST_CASE("move assignment doesn't leak the descriptor that was there before") {
    int first = new_fd();
    int second = new_fd();
    {
        Socket a(first);
        Socket b(second);
        a = std::move(b);
        CHECK(a.fd() == second);
        CHECK(is_open(second));
    }
    CHECK_MESSAGE(!is_open(first), "the first descriptor was never closed");
    CHECK(!is_open(second));
}

TEST_CASE("assigning a Socket to itself is harmless") {
    int fd = new_fd();
    Socket a(fd);
    Socket& same = a;
    a = std::move(same);
    CHECK(a.fd() == fd);
    CHECK(is_open(fd));
}

TEST_CASE("reset closes once") {
    int fd = new_fd();
    Socket s(fd);
    s.reset();
    CHECK(!is_open(fd));
    CHECK(!s);
    int reused = new_fd();  // the system usually gives out the same number again
    s.reset();
    { Socket gone(std::move(s)); }
    CHECK_MESSAGE(is_open(reused), "a second close hit somebody else's descriptor");
    ::close(reused);
}

TEST_CASE("release gives the descriptor away") {
    int fd = new_fd();
    {
        Socket s(fd);
        CHECK(s.release() == fd);
        CHECK(!s);
    }
    CHECK_MESSAGE(is_open(fd), "the Socket closed a descriptor it had given away");
    ::close(fd);
}

TEST_CASE("sockets can live in a vector") {
    std::vector<int> fds;
    {
        std::vector<Socket> all;
        for (int i = 0; i < 20; ++i) {
            fds.push_back(new_fd());
            all.emplace_back(fds.back());
        }
        CHECK(std::ranges::all_of(fds, is_open));
    }
    CHECK(std::ranges::none_of(fds, is_open));
}

TEST_CASE("socket_pair gives two connected sockets") {
    auto [a, b] = socket_pair();
    REQUIRE(static_cast<bool>(a));
    REQUIRE(static_cast<bool>(b));
    REQUIRE(::send(a.fd(), "hi", 2, 0) == 2);
    char buffer[10];
    CHECK(::recv(b.fd(), buffer, sizeof buffer, 0) == 2);
}

TEST_CASE("socket_pair reports an error") {
    // Allow no new descriptors for a moment, so that the system call must fail.
    rlimit before{};
    ::getrlimit(RLIMIT_NOFILE, &before);
    rlimit none = before;
    none.rlim_cur = 0;
    ::setrlimit(RLIMIT_NOFILE, &none);
    int code = 0;
    try {
        auto p = socket_pair();
    } catch (const std::system_error& e) {
        code = e.code().value();
    }
    ::setrlimit(RLIMIT_NOFILE, &before);
    CHECK_MESSAGE(code == EMFILE, "expected a std::system_error with the code EMFILE (too many open files)");
}
