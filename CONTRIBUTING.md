# Contributing

Thank you for helping! Small corrections are as welcome as new exercises.

## How an exercise is put together

An exercise called `vectors1` in chapter `04_collections` consists of:

| File | Purpose |
|---|---|
| `exercises/04_collections/01_vectors1/vectors1.hpp` | What the learner edits. The comment at the top explains the idea and the task. |
| `exercises/04_collections/01_vectors1/vectors1_test.cpp` | The tests, which the learner doesn't edit. |
| `solutions/04_collections/01_vectors1/vectors1.hpp` | The commented solution: only the edited files, not the tests. |
| `curriculum/04_collections.toml` | Title, kind, difficulty, concepts, links and hints. |

Every `.cpp` file in the exercise folder is compiled and linked together. The folder itself is on the include path, and so are the libraries in `third_party`.

### Settings in the TOML file

```toml
[[exercise]]
id = "vectors1"             # unique in the whole course: letters, digits, _
dir = "01_vectors1"         # NN_id
title = "Lists that grow"
kind = "complete"           # fix, complete, predict, debug, write tests, optimize, refactor, project
mode = "test"               # run, test, mutate, cmake
level = 1                   # 1 to 5 stars
edit = ["vectors1.hpp"]     # what the learner changes, main file first
concepts = ["std::vector", "push_back"]
docs = ["https://en.cppreference.com/w/cpp/container/vector"]
hints = [                   # two to five, from a nudge to nearly the answer
  'Use single quotes, so backslashes and "quotes" need no escaping.',
  '''Three single quotes allow text with 'quotes' and several lines.''',
]
expect = '''                # run mode: the exact output (trailing spaces are ignored)
...
'''

# Optional
input = "3 4\n"             # run mode: standard input
sanitize = "address"        # address (with undefined, the default), thread, none
optimize = true             # -O2 without sanitizers, for performance exercises
timeout = 10                # seconds the program may run
flags = ["-Werror=switch"]  # extra compiler flags
libs = ["gtest"]            # compiled libraries: gtest (with gmock), sqlite3, benchmark

[[exercise.mutant]]         # mutate mode: bugs the learner's tests must catch
desc = 'the discount is also given for exactly 100, not only above it'
file = "price.hpp"          # a file next to the tests
old = "total > 100"         # must occur exactly once
new = "total >= 100"
```

`mode` decides how an exercise is checked:

- `run` builds the program, runs it and compares its output with `expect`.
- `test` builds it with its [doctest](https://github.com/doctest/doctest) tests and runs them. The `main` function comes from `support/doctest_main.cpp`. With `libs = ["gtest"]` the tests use GoogleTest instead.
- `mutate` is for "write tests" exercises: the learner's tests must pass on the real code and fail on every planted bug.
- `cmake` configures the folder with CMake, builds it and runs `ctest`. The environment variable `CPPLING_ROOT` holds the path of the course, for using `third_party`.

Programs are built with `-std=c++23 -Wall -Wextra` and AddressSanitizer plus UndefinedBehaviorSanitizer, unless the settings say otherwise.

## What makes a good exercise

- It teaches one idea, and it only needs what earlier chapters explained.
- The comment at the top explains that idea to somebody who has never met it, then says exactly what to do.
- Its failure messages tell the learner what was expected and why it matters.
- The exercise file never gives the answer away, and neither do the tests. Hints go from a nudge to nearly the solution.
- It works offline and finishes in a few seconds. Time is simulated where possible. Performance is checked by counting (allocations, comparisons, copies), or with a very generous margin.
- It compiles with GCC 13 and Clang 19, on Linux and macOS. GCC 13 has no `<print>`, `<generator>`, `<flat_map>` or `<mdspan>`, so don't use them.

## Before you open a pull request

```sh
./cppling dev verify vectors1   # exercises matching "vectors1" start unsolved, and their solutions pass
./cppling dev snapshot          # stores the originals and updates the course table in the README
./cppling dev test              # tests of cppling itself
```

`dev snapshot` stores the exercises as they are on disk, so make sure they are **unsolved** first. `dev verify` without a filter checks the whole course.

## The website

The website is generated from the same files:

```sh
./cppling dev site _site
```

The templates are in `src/site/templates`. GitHub Actions publishes the site on every push to the default branch.
