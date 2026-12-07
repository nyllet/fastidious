# Contributing to fastidious

Thank you for looking at fastidious. It is a young project and there is a
great deal still to do, so contributions of almost any size are welcome — a
failing test case is as useful as a fix.

## Getting started

- [Dependencies and setup](./docs/setup.md)
- [Why global variables are rejected](./docs/global.md), which is the clearest
  worked example of how language decisions are made here

```sh
cmake -B build_debug -DCMAKE_BUILD_TYPE=Debug .
cmake --build build_debug --parallel "$(getconf _NPROCESSORS_ONLN)"
./build_debug/fastidious --output-dir /tmp/hello \
    tests/regression/hello_worlds/minimal.py
cd /tmp/hello && mkdir build && cd build && cmake .. && make && ./minimal
```

That last line is worth doing once before changing anything: fastidious does
not run your program, it writes a C++ project you then build, and seeing the
generated source makes the rest of the codebase much easier to read.

`src/main.cpp` is the whole pipeline in one place and is the right file to read
first.

## Supported platforms

**Linux is where development happens**, and the only platform the suite is run
on by hand, under valgrind.

**The suite passes on macOS too, on every push.** Every test program is
transpiled, built with Apple's clang against libc++, run, and compared against
what `python3` prints; every negative test is refused, and the pinned ones
against the exact diagnostic they expect. That is the only evidence this
project has that it works anywhere but the machine it was written on, and it
is what the macOS job is for — a compiler and a standard library that disagree
with the ones here are the cheapest way to find out what was never portable.

**CI runs a build and a test run for each platform, each in a file of its
own.** The builds — [`linux.yml`](.github/workflows/linux.yml) and
[`macos.yml`](.github/workflows/macos.yml) — configure and compile fastidious
in Debug and in Release. The test runs —
[`linux-tests.yml`](.github/workflows/linux-tests.yml) and
[`macos-tests.yml`](.github/workflows/macos-tests.yml) — run `tools/status.sh`
and then `tools/pre-commit.sh`, which is the whole suite.

They are separate files because a badge points at a workflow file: a failing
test would otherwise turn the build badge red and say nothing about which of
the two broke.

**valgrind does not run in CI.** `tools/pre-commit.sh` uses it where it finds
it, and CI deliberately does not install it — it is run locally instead.

The aim is for fastidious to work on anything calling itself unix, and the
further you get from the two CI runs the more likely you are to be the first
person there. If you try it on \*BSD, illumos or anything else, we would like
to hear how it went — a bug report is welcome, and a pull request with a fix
more so.

**All code must compile with both g++ (>= 14) and clang++ (>= 19).**
`tools/pre-push.sh` checks that against every version of each it can find on
your `PATH`. The two disagree often enough to be worth the trouble: libstdc++
supplies many headers transitively that libc++ does not, which is why the
missing-include check below is enforced.

## How the project is tested

Every test is a `.py` file, and **each one lives in exactly one of five
directories**. Which directory a test belongs in is a real decision, not filing
— it is how the project states what it believes:

- `tests/regression` — must transpile, build, and print exactly what `python3`
  prints
- `tests/backlog` — *meant* to work, does not yet. Failing is the expected state.
  `backlog/negative` is its mirror: *meant* to be refused, and is not yet
- `tests/deviations` — works, but its token stream deliberately differs from
  CPython's
- `tests/extensions` — fastidious means something python does not; expected
  output is checked in
- `tests/negative` — must be **rejected**

**What supplies the expected output is what separates them**: `python3 <file>`
for regression and deviations, a checked-in `<name>.expected` for extensions,
and nothing at all for negative, which only has to exit non-zero.

`tests/backlog/README.md` and `tests/extensions/README.md` explain the two
subtler ones.

Two distinctions catch everybody at least once:

- **`tests/negative` is for what fastidious refuses on purpose, not for what it
  has not got round to.** A program that is ordinary python and merely
  unimplemented belongs in `tests/backlog`. Several negative tests are
  perfectly good python that fastidious rejects by design — block scope, `pass`
  placement, deprecated type comments — and their docstrings say so.
- **A backlog entry has to be a program that fails.** A complaint about the
  *shape* of working generated code cannot be a `.py` file, because
  `tools/status.sh` would see it pass and report it as ready for promotion on
  every run. It goes in the docstring of a test that generates that shape, and
  `tests/backlog/README.md` indexes it.
- **A rule nobody has written yet has somewhere to live.**
  `tests/backlog/negative` holds programs fastidious accepts and should
  refuse — being accepted is the expected state there, and the day one is
  refused it moves to `tests/negative`. See its `README.md`.

Every test's docstring explains what it is for; a backlog entry's says what it
is waiting for. Please keep that up — it is the only thing that makes the
backlog readable as a to-do list.

## Before you push

- `tools/status.sh` — transpiles, builds and diffs every test; reports every
  category in one pass.
- `tools/pre-commit.sh` — the full gate: linters, valgrind, cppcheck,
  clang-tidy.
- `tools/pre-push.sh` — rebuilds with every g++ and clang++ found, then checks
  coverage.

**Start with `tools/status.sh`.** It runs no linters and no valgrind, so it is
quick enough to use while working, and it exits non-zero if any test is in the
wrong category — including telling you when a backlog entry has started
passing and should be promoted.

**`tools/pre-commit.sh` is the gate**, and is meant to be usable as a git
`pre-commit` hook. It finds its own build directory, rebuilds it first, and
then for every test runs `mypy --strict`, `pyflakes3` and `pylint`, diffs the
token stream against CPython's own tokenizer, transpiles under valgrind, builds
the generated C++, diffs its output against `python3`'s, and runs cppcheck and
the include check below over the generated sources. Around that loop it runs
vulture over the test programs, lints the python under `cmake/` and `tools/`,
checks the shell scripts and the markdown, and confirms that everything in
`tests/negative` is rejected without crashing. It finishes with cppcheck and
clang-tidy over fastidious's own code.

It **requires** `clang-format`, `clang-tidy`, `cppcheck`, `mypy` and `pylint`
on `PATH`, and exits 1 without any one of them. `pyflakes3`, valgrind,
`vulture`, `shellcheck` and `mdl` are used where they are found and warned
about where they are not, so a machine missing one still gets the rest of the
suite — without valgrind the transpiler runs bare, and nothing checks it for
memory errors.

**`-j <jobs>`** bounds the two steps that can use more than one core, the
rebuild and the closing clang-tidy sweeps. The default is every core; a machine
that cannot take that sets `FASTIDIOUS_JOBS` once in a profile rather than
passing the flag every run, and `-j` beats both.

Two practical warnings, both learned the hard way:

- **Do not edit a shell script while it is running.** Bash reads a script
  incrementally from a file offset, so an edit shifts the bytes underneath it
  and it resumes mid-token. This has cost whole gate runs.
- **Do not run two gates at once in the same working tree.** Each run keeps
  its scratch files in a directory of its own from `mktemp`, but both would
  still reformat the same sources and rebuild the same build directory. Two
  separate clones or `git worktree`s can run side by side.

## Code style

- **clang-format decides**, using the checked-in `.clang-format`;
  `tools/pre-commit.sh` runs it over `src/`, `include/` and
  `usr/include/fastidious`.
- **120 columns**, for C++ and for the python fastidious reads. The C++ limit
  is `ColumnLimit` in `.clang-format`; the python one lives in
  `src/source_check.cpp` and is mirrored in the `pylint --max-line-length` that
  `tools/pre-commit.sh` passes. They are deliberately separate so either can
  move.
- **`-Werror -Wall -Wextra -Wpedantic -Wundef -Wnon-virtual-dtor`**, plus
  `-Wconversion -Wshadow -g -O0` in a Debug build, and `-Wdocumentation
  -Wweak-vtables` under clang — the last two catch things g++ has no warning
  for at all, a doc comment orphaned by an insertion among them. Configure
  with `-DSTOP_AT_FIRST_ERROR=ON` to see only the first compile error — g++ is
  then given `-fmax-errors=1` and clang++ `-ferror-limit=1`. It is off by
  default, so the compiler's own limit applies.
- **`misc-include-cleaner` is enforced** as an error, over fastidious's own
  sources *and over every project it generates*. Include what you use: a
  missing include compiles fine under libstdc++ and fails under libc++, and
  that is exactly the difference between the two CI jobs — in what fastidious
  writes as much as in fastidious itself.
- **bison runs with `-Wall -Werror -Weverything`.** The grammar reports zero
  conflicts today and should stay that way.
- Comments should say **why**, not what. The codebase leans heavily on this —
  most comments exist because something non-obvious was measured, and they
  name what was measured.

The python under `cmake/` and `tools/` is linted too, by the same
`mypy --strict`, `pyflakes3` and `pylint`, and is expected to score 10.00/10.

## Adding a test

Three traps that have each bitten more than once:

1. **A standalone comment changes the token stream.** fastidious treats a
   comment as a statement and emits `NEWLINE` where CPython emits `NL`. That is
   a deliberate deviation, but it means a regression test with a comment on a
   line of its own will fail the tokenizer cross-check. Put the explanation in
   the docstring, or use a trailing comment, which tokenizes identically.
2. **cppcheck folds constants.** It runs over the *generated* C++ with
   `--enable=all`, so `flag = True` followed by `if not flag` is "condition is
   always false" and fails the gate. Derive values from `len(sys.argv)`, and
   ask a container about itself through a function so its size is not visible
   to the caller's analysis.
3. **A new positive test is not finished when it matches python.** It also has
   to produce C++ that cppcheck accepts.

A negative test may check in the exact diagnostic it expects, as
`<name>.expected-error` beside the `.py`. That is optional, and it is what
makes a test about *wording* mean anything, since the loop otherwise only
requires a non-zero exit.

A test whose subject is the *shape* of the generated C++ rather than what the
program prints may pin that too, as `<name>.expected-cpp`: running the program
cannot tell a `# fastidious_type: unsigned long` declaration from an `int` one,
since both print the same text. `tools/generated_code.py --regenerate <file>`
writes one and the gate diffs it on every run. **Read the diff a regeneration
makes** — a pin refreshed out of habit has stopped testing anything.

## Adding an AST node

Every node in `include/ast/` declares **two** classes side by side in one file:
the python-facing node, which the parser builds and the validator and
type-inference passes walk, and its `ir::` twin, which is the only thing the
code generator ever sees. A node crosses over through its own `cloneAsIr()`;
`LoweringPass` only decides which file the result is written to.

So a new node kind means both classes, both `.cpp` halves, and the visitor
interfaces, together. Concretely, a statement node implements three `accept`
methods — `SemanticValidator` and `TypeInferenceVisitor` on the python side,
`CodeGeneratingVisitor` on the `ir::` side — declared across the two visitor
interfaces in `include/fastidious_node_visitor.hpp` and
`include/cpp_node_visitor.hpp`.

`src/ast/pass_statement.cpp` and `src/ast/break_statement.cpp` are the smallest
complete examples, 45 lines each, and are the right things to copy.

Two rules about where work belongs, both of which this project has got wrong
and fixed more than once:

- **Recognising which python construct this is belongs in lowering**, not in
  the code generator. If codegen has to dig through the ir with `dynamic_cast`
  to work out what something means, the ir is still carrying python rather
  than C++.
- **A check that asks a symbol for its type belongs in
  `TypeInferenceVisitor`**, which runs *after* `SemanticValidator`. Put it in
  the validator and it will appear to work for literals and silently skip every
  variable.

## Reporting a bug

A good report has the python that went in, what fastidious did, and what you
expected instead. If the generated C++ compiled but behaved differently from
`python3`, say so explicitly — that is the most serious kind of bug here, and
the hardest to notice.

Please say which platform and which compiler, especially if it is not Linux and
g++.

## Pull requests

- Run `tools/status.sh` at least; `tools/pre-commit.sh` if you can spare the
  time.
- Add a test. Which of the five directories it goes in is part of the change.
- Keep the docstring honest about what the test proves and what it does not.

## Licensing

fastidious is **GPLv3 or later**, and every source file carries the FSF
per-file notice. Please keep it on files you add.

**The runtime headers under `usr/include/fastidious` are MIT**, not GPL, and
that is deliberate: they are copied verbatim into the C++ project fastidious
generates, so they end up inside the user's own program. Where a file sits does
not change its licence — its own terms do.

By contributing you agree that your contribution is licensed on those same
terms.
