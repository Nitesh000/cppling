<div align="center">

<table><tr><td align="left"><pre>
    _______                        _ _
   / O   O \       ___ _ __  _ __ | (_)_ __   __ _
+_/   \_/   \_+   / __| '_ \| '_ \| | | '_ \ / _` |
  \   C++   /    | (__| |_) | |_) | | | | | | (_| |
   \_______/      \___| .__/| .__/|_|_|_| |_|\__, |
     d   b            |_|   |_|              |___/
</pre></td></tr></table>

### Learn C++ by fixing small programs, in your own editor

[**Website**](https://nitesh000.github.io/cppling/) · [**Get started**](#get-started) · [**The course**](#the-course) · [**Roadmap**](https://nitesh000.github.io/cppling/roadmap/) · [**Contributing**](CONTRIBUTING.md)

[![CI](https://github.com/Nitesh000/cppling/actions/workflows/ci.yml/badge.svg)](https://github.com/Nitesh000/cppling/actions/workflows/ci.yml)
![C++23](https://img.shields.io/badge/C%2B%2B-23-00599C?logo=cplusplus&logoColor=white)
![MIT licence](https://img.shields.io/badge/licence-MIT-f5b829)

</div>

cppling is a set of small C++ programs that are broken, unfinished or slow. You repair them in the editor you already use, and cppling checks your work every time you save. It starts at "what is a variable" and ends with a key-value store that survives crashes, by way of ownership, templates, threads, networking and the libraries C++ teams use at work.

![The cppling dashboard: chapters with progress bars on the left, details of the selected exercise on the right](assets/dashboard.png)

## Get started

You need Git and a compiler for C++23: GCC 13 or newer, or Clang 19 or newer. A few exercises also need CMake 3.25 or newer. The libraries come with the course.

| System | Install with |
|---|---|
| Ubuntu 24.04, Debian 13 | `sudo apt install git g++ cmake` |
| Fedora | `sudo dnf install git gcc-c++ libasan libubsan libtsan cmake` |
| Arch Linux | `sudo pacman -S git gcc cmake` |
| macOS | `brew install git llvm cmake` |
| Windows | [WSL](https://learn.microsoft.com/windows/wsl/install), then the Ubuntu line |

The course is tested on Linux with GCC 13. The other systems and compilers are expected to work; if one doesn't, please [open an issue](https://github.com/Nitesh000/cppling/issues).

```sh
git clone https://github.com/Nitesh000/cppling.git
cd cppling
./cppling
```

1. Press <kbd>c</kbd> to open your current exercise. The screen shows which file to edit.
2. Open that file in your editor, read the comment at the top, change the code and **save**.
3. When it turns green, press <kbd>n</kbd> for the next one. Stuck? <kbd>h</kbd> gives you a hint.

Your progress is saved on your computer, so you can stop whenever you like.

> [!NOTE]
> Your editor will underline errors in exercises you haven't reached yet. That is expected: broken code is what you're here to fix.

## When something fails

You see the line, what the compiler says, what that means and what to do about it:

```text
✗ Doesn't build yet: 1 problem to fix

exercises/01_basics/01_hello/hello.cpp:21:39
   20 │ int main() {
   21 │     std::cout << "Hello, C++!" << '\n'
      │                                       ▲
   22 │     cout << "Let's build something fast." << '\n';
  expected ';' before 'cout'

  A statement or declaration isn't finished: the `;` is missing. The
  compiler only notices at the next word, so it often points at the line
  below the mistake.
  → Look at the end of the line it points at, and of the line above, and
    add the `;`. A `struct` or `class` also needs one after its closing
    brace.

Stuck? ./cppling hint hello
```

Programs run under AddressSanitizer and UndefinedBehaviorSanitizer, so most memory errors are reported even when the program seems to work. Run `./cppling check --raw` if you want to see exactly what the tools printed. [Reading errors](https://nitesh000.github.io/cppling/start/#errors) explains the most common messages.

## Commands

The dashboard does everything, but each step is also a command. Leave out the exercise to use the current one, or name it by its id, its number or its path.

| Command | What it does |
|---|---|
| `./cppling` | Open the dashboard |
| `./cppling watch` | Open the current exercise and check it on every save |
| `./cppling check [exercise]` | Check once. `--raw` shows the compiler's own output, `--all` checks everything you solved |
| `./cppling hint [exercise]` | Show the next hint. `--all` shows all of them |
| `./cppling solution [exercise]` | Show our solution |
| `./cppling next` | Move on to the next unsolved exercise |
| `./cppling goto <exercise>` | Jump to any exercise |
| `./cppling open [exercise]` | Open the file in your editor |
| `./cppling list [chapter]` | List the exercises and what you have solved |
| `./cppling stats` | Show XP, rank, streak and progress per chapter |
| `./cppling reset <exercise>` | Start an exercise over. Your version is backed up first |
| `./cppling doctor` | Check that your setup works |

## Eight kinds of exercise

| Kind | Your job |
|---|---|
| **fix** | The program doesn't compile or gives the wrong answer. Repair it. |
| **complete** | Write the missing part until the tests pass. |
| **predict** | Say what the code prints *before* you run it. |
| **debug** | It compiles and looks right, but it isn't. Find out why. |
| **write tests** | We plant bugs in working code. Your tests have to catch every one. |
| **optimize** | It is correct but slow. Make it fast. |
| **refactor** | It works, but nobody wants to maintain it. Clean it up. |
| **project** | Combine what you learned into something you could really use. |

## The course

The chapters build on each other, so the best route is from top to bottom. If you already know some C++, the [roadmap](https://nitesh000.github.io/cppling/roadmap/#where-to-start) tells you where to jump in.

<!-- course:begin -->
**360 exercises in 36 chapters.**

### Foundations

| | Chapter | Exercises | You'll meet |
|--:|---|--:|---|
| 1 | [Basics](exercises/01_basics) | 9 | int main(), variables, const, integer division, std::format, blocks, std::cin, input and output |
| 2 | [Control flow](exercises/02_control_flow) | 8 | if, for, range-based for, enum class, switch, break, TEST_CASE, loops |
| 3 | [Functions](exercises/03_functions) | 10 | parameters, overloading, default arguments, struct, recursion, lambda, capture by copy, std::function, declaration, functions |
| 4 | [Collections & text](exercises/04_collections) | 11 | std::vector, std::array, copying, std::string, std::string_view, std::map, std::unordered_set, std::ranges::sort, iterators, UTF-8 |
| 5 | [Structs & classes](exercises/05_structs_classes) | 9 | struct, class, constructors, const member functions, operator overloading, operator&lt;=>, static members, TEST_CASE, class design |
| 6 | [Pointers & memory](exercises/06_pointers_memory) | 8 | pointers, nullptr, stack and heap, dangling pointers, const correctness, pointer arithmetic, linked list |

### Core C++

| | Chapter | Exercises | You'll meet |
|--:|---|--:|---|
| 7 | [RAII & smart pointers](exercises/07_raii_ownership) | 10 | destructors, RAII, std::unique_ptr, std::shared_ptr, std::weak_ptr, copy constructor, rule of zero, ownership design |
| 8 | [Move semantics](exercises/08_move_semantics) | 9 | std::move, move constructor, use after move, parameter passing, copy elision, copy and swap, noexcept, forwarding references, move-only types |
| 9 | [Polymorphism](exercises/09_polymorphism) | 10 | inheritance, abstract classes, dynamic dispatch, virtual destructor, object slicing, override, std::variant, type erasure, contract tests, interfaces |
| 10 | [Errors](exercises/10_errors) | 9 | throw, exception classes, stack unwinding, strong exception guarantee, std::optional, std::expected, std::error_code, CHECK_THROWS_AS, error handling strategy |
| 11 | [Templates](exercises/11_templates) | 9 | function templates, class templates, non-type template parameters, full specialization, dependent names, parameter packs, template argument deduction, if constexpr |
| 12 | [Concepts & compile time](exercises/12_compile_time) | 11 | constexpr, constant expressions, concepts, overloading on concepts, type traits, SFINAE, consteval, class types as template parameters, CRTP, testing constraints, dimensional analysis in types |
| 13 | [Algorithms & ranges](exercises/13_ranges_algorithms) | 9 | std::ranges::count_if, std::remove, projections, std::views, lazy evaluation, std::partial_sort, iterators, std::ranges::view_interface, std::views::split |
| 14 | [Testing](exercises/14_testing) | 11 | TEST_CASE, table-driven tests, SUBCASE, fake clock, dependency injection, GoogleTest, GoogleMock, property-based testing, fuzzing, golden files, test doubles |
| 15 | [Standard library](exercises/15_stdlib) | 11 | std::chrono, year_month_day, std::mt19937, std::filesystem, std::istream, std::regex, std::formatter, std::from_chars, &lt;bit>, std::bitset, std::chrono::sys_days |

### Building programs

| | Chapter | Exercises | You'll meet |
|--:|---|--:|---|
| 16 | [Build systems & linking](exercises/16_build_systems) | 11 | One Definition Rule, #pragma once, anonymous namespace, pimpl, extern "C", CMake, PUBLIC, PRIVATE, INTERFACE, ctest, option, install, project layout |

### Advanced C++

| | Chapter | Exercises | You'll meet |
|--:|---|--:|---|
| 17 | [Concurrency](exercises/17_concurrency) | 13 | std::jthread, data race, deadlock, std::condition_variable, std::async, thread arguments, std::stop_token, std::shared_mutex, std::latch, std::call_once, producer and consumer, thread pool, worker threads |
| 18 | [Coroutines](exercises/18_coroutines) | 9 | co_await, co_yield, promise_type, await_ready, Task&lt;T>, symmetric transfer, event loop, dangling references, channels |
| 19 | [Atomics & lock-free](exercises/19_atomics_lock_free) | 9 | std::atomic, memory order, release and acquire, compare_exchange_weak, std::atomic_flag, ring buffer, ABA problem, seqlock, MPMC queue |
| 20 | [Undefined behaviour & tools](exercises/20_undefined_behaviour) | 10 | undefined behaviour, signed overflow, dangling references, strict aliasing, default member initialisers, order of evaluation, AddressSanitizer, compiler warnings, preconditions, parsing untrusted input |

### Popular libraries

| | Chapter | Exercises | You'll meet |
|--:|---|--:|---|
| 21 | [Everyday libraries](exercises/21_libraries) | 11 | nlohmann/json, to_json, {fmt}, spdlog, CLI11, toml++, magic_enum, Taskflow, ConcurrentQueue, Google Benchmark |
| 22 | [Networking](exercises/22_networking) | 12 | big endian, TCP, RAII, framing, testing protocols, poll, UDP, deadlines, Asio, asio::awaitable, event loop |
| 23 | [HTTP services](exercises/23_http_services) | 9 | HTTP/1.1, cpp-httplib, REST, middleware, retries, HMAC, ETag, cursor pagination |
| 24 | [Databases with SQLite](exercises/24_databases) | 11 | SQLite, prepared statements, NULL, SQL injection, transactions, schema migrations, repository pattern, indexes, N+1 problem, connection pool, job queue |

### Deep C++

| | Chapter | Exercises | You'll meet |
|--:|---|--:|---|
| 25 | [Memory internals](exercises/25_memory_internals) | 10 | alignment, vtable, placement new, arena, allocator, std::pmr, small buffer optimisation, object pool, cache line, memory allocator |
| 26 | [Performance](exercises/26_performance) | 10 | benchmark, const&, std::string::reserve, structure of arrays, branch prediction, false sharing, std::unordered_map, instruction-level parallelism, complexity, std::string_view |
| 27 | [Build your own STL](exercises/27_own_stl) | 10 | std::unique_ptr, std::vector, short string optimisation, std::optional, std::shared_ptr, type erasure, std::list, open addressing, std::variant, ring buffer |
| 28 | [Systems programming](exercises/28_systems_programming) | 12 | bit masks, C interop, byte order, varint, fork, pipe, sigaction, mmap, dlopen, state machine, tokenizer |
| 29 | [Numerics, graphics & games](exercises/29_numerics_games) | 11 | floating point, cancellation, matrix multiplication, vectors, game loop, bounding boxes, spatial hashing, entity component system, dual numbers, random numbers, ray tracing |

### Industry expert

| | Chapter | Exercises | You'll meet |
|--:|---|--:|---|
| 30 | [Design patterns](exercises/30_design_patterns) | 10 | Strategy, Observer, Builder, Factory, Command, State machine, Visitor, Decorator, policy-based design |
| 31 | [Software architecture](exercises/31_architecture) | 9 | hexagonal architecture, dependency injection, event bus, ABI stability, value semantics, modular monolith, error handling strategy, characterisation tests, compensation |
| 32 | [Production readiness](exercises/32_production) | 11 | graceful shutdown, exponential backoff, circuit breaker, token bucket, metrics, structured logging, idempotency key, liveness, configuration, deadline propagation, resilience |
| 33 | [Delivery](exercises/33_delivery) | 9 | Docker, continuous integration, semantic versioning, hardening, feature flags, canary release, secrets, crash reporting, pipeline |
| 34 | [Low latency & trading](exercises/34_low_latency) | 9 | percentiles, fixed point, binary protocols, lock-free queue, object pool, order book, pre-trade risk, timers, matching engine |
| 35 | [Distributed systems](exercises/35_distributed_systems) | 12 | Lamport clock, causality, consistent hashing, replication, lease, gossip protocol, CRDT, saga, two-phase commit, Raft, eventual consistency |
| 36 | [Capstone projects](exercises/36_capstones) | 8 | recursive descent, event loop, LSM tree, work stealing, load balancing, lexer, inverted index, Raft |

<!-- course:end -->

### Libraries you'll learn by using them

| For | Libraries |
|---|---|
| Testing and measuring | [GoogleTest and GoogleMock](https://github.com/google/googletest), [doctest](https://github.com/doctest/doctest), [Google Benchmark](https://github.com/google/benchmark) |
| Everyday tools | [{fmt}](https://github.com/fmtlib/fmt), [spdlog](https://github.com/gabime/spdlog), [magic_enum](https://github.com/Neargye/magic_enum) |
| Command lines, configuration, data | [CLI11](https://github.com/CLIUtils/CLI11), [toml++](https://github.com/marzer/tomlplusplus), [JSON for Modern C++](https://github.com/nlohmann/json) |
| Concurrency | [Taskflow](https://github.com/taskflow/taskflow), [moodycamel::ConcurrentQueue](https://github.com/cameron314/concurrentqueue) |
| Networks and HTTP | [Asio](https://github.com/chriskohlhoff/asio), [cpp-httplib](https://github.com/yhirose/cpp-httplib) |
| Databases | [SQLite](https://www.sqlite.org) |

They are in `third_party`, each with its own licence, so everything works offline and without a package manager.

## Where things are

```text
exercises/    the programs you edit, one folder each, with the tests in separate _test.cpp files
solutions/    our commented solutions, in the same layout
curriculum/   titles, hints and the original exercises that "reset" restores
third_party/  the libraries
src/          the cppling program itself
```

Exercises never contain their answers. In VS Code the `solutions` and `curriculum` folders are hidden from the file list and from search, so you won't trip over an answer by accident. In other editors, just leave those two folders closed until you want them.

## Editor tips

- **VS Code:** install the recommended [clangd extension](https://marketplace.visualstudio.com/items?itemName=llvm-vs-code-extensions.vscode-clangd). <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>B</kbd> (<kbd>⇧⌘B</kbd> on a Mac) checks the exercise you have open.
- **Vim, Neovim, Emacs, Zed, Helix and others:** any editor that uses [clangd](https://clangd.llvm.org) finds the right settings in `compile_flags.txt`.
- **Any editor:** press <kbd>e</kbd> in the dashboard to open the current file. cppling uses `CPPLING_EDITOR`, then `VISUAL` and `EDITOR`. For example: `export CPPLING_EDITOR=code`.
- **Another compiler:** `CPPLING_CXX=clang++-19 ./cppling` uses that one.
- **Side by side:** keep `./cppling watch` in a terminal next to your editor.

## Getting new exercises

Commit your work, then pull:

```sh
git add exercises && git commit -m "My solutions so far"
git pull --no-rebase
```

Your progress is stored in `.cppling/`, which isn't tracked by Git, so pulling never touches it.

## Contributing

New exercises, better hints and corrected mistakes are all welcome. [CONTRIBUTING.md](CONTRIBUTING.md) explains how an exercise is put together and how to check one.

## Thanks

To [Rustlings](https://github.com/rust-lang/rustlings), which showed how well this way of learning works, to its Go sibling [golangling](https://github.com/Nitesh000/golangling), and to the authors of every library in the course. The code is available under the [MIT licence](LICENSE).
