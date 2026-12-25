# fastidious

Builds, in Debug and Release:
[![Linux build][linux-badge]][linux-ci]
[![macOS build][macos-badge]][macos-ci]

The test suite, `tools/pre-commit.sh`:
[![Linux tests][linux-tests-badge]][linux-tests-ci]
[![macOS tests][macos-tests-badge]][macos-tests-ci]

[linux-badge]: https://github.com/nyllet/fastidious/actions/workflows/linux.yml/badge.svg?branch=main
[linux-ci]: https://github.com/nyllet/fastidious/actions/workflows/linux.yml
[macos-badge]: https://github.com/nyllet/fastidious/actions/workflows/macos.yml/badge.svg?branch=main
[macos-ci]: https://github.com/nyllet/fastidious/actions/workflows/macos.yml
[linux-tests-badge]: https://github.com/nyllet/fastidious/actions/workflows/linux-tests.yml/badge.svg?branch=main
[linux-tests-ci]: https://github.com/nyllet/fastidious/actions/workflows/linux-tests.yml
[macos-tests-badge]: https://github.com/nyllet/fastidious/actions/workflows/macos-tests.yml/badge.svg?branch=main
[macos-tests-ci]: https://github.com/nyllet/fastidious/actions/workflows/macos-tests.yml

A transpiler from a restricted subset of Python to modern, idiomatic C++26.

fastidious only transpiles code it can turn into C++ that a human would be happy to
read and maintain. That puts real constraints on the input: transpiling *all* Python
is explicitly not a goal. The goal is to combine the best of both languages.

> **Status: early.** A useful amount works — classes, functions, control flow,
> f-strings, lists and imports — but a great deal does not yet. See
> [Project status](#project-status) before you try it on real code.

## An example

Give it this Python:

```python
"""Define a Dog class and use it wisely"""
class Dog:
    """A dog defined as a class"""
    species = "Canis familiaris"  # Class attribute (shared by all instances)

    def __init__(self, name: str, age: int):
        self.name = name
        self.age = age

    def bark(self) -> str:
        """Create and return a woof"""
        return f"{self.name} says woof!"

def main() -> None:
    """create a dog and make it bark"""
    my_dog = Dog("Rex", 3)  # Create an instance of Dog
    print(my_dog.bark())    # Output: Rex says woof!
```

and it writes a small CMake project: `include/Dog.hpp`, `src/classes/Dog.cpp`,
`src/dog.cpp` and a `CMakeLists.txt` to build them.

```cpp
#pragma once

#include <string>
#include <string_view>

/**
 * @brief A dog defined as a class
 */
class Dog {
 public:
  static constexpr std::string_view species = "Canis familiaris";
  explicit Dog(const std::string& name_, int age_);

  /**
   * @brief Create and return a woof
   */
  std::string bark() const;

  std::string name;
  int age;
};
```

```cpp
#include "Dog.hpp"
#include <string>

Dog::Dog(const std::string& name_, int age_) : name(name_), age(age_) {}

std::string Dog::bark() const {
  return this->name + " says woof!";
}
```

Note what carried over: the docstrings became Doxygen comments, the class attribute
became a `static constexpr` constant, the type annotations became real C++ types, the
attributes `__init__` sets became the constructor's member initialisers, the f-string
became string concatenation, a method that changes nothing became `const`, and in
`src/dog.cpp` the trailing comments are still on the lines they belonged to. That is the
whole point — the output is meant to be read.

Docstrings become Doxygen comments, and the two conventions line up: PEP 257 asks for
a one-line summary, a blank line, then the details, which is exactly the shape Doxygen
wants. The summary becomes the `@brief`. Run Doxygen over the output and you get
documentation you did not have to write twice.

## Why bring the two languages together

**What Python is good at.** It is concise. You can achieve a great deal in far fewer
lines than in most other languages, C++ included, and being concise is often also a
way of being clear: less code to read makes a large application easier to understand.
Python is also well documented, probably the most popular programming language in the
world, and has a rich standard library.

That last point is one of this project's main concerns. Supporting the Python standard
library is a daunting task, so the strategy is to start with the modules people
actually use most.

**What C++ is good at.** It may require more typing — unless, of course, you use a
transpiler to write it for you — but it states the programmer's intent far more
explicitly to whoever reads the code next. Explicit types are explicit intent.

The other big win is the linker. In a large application, changing the signature of a
function in a dynamic, runtime-oriented language leaves you hunting for every call
site by hand. In C++ the linker is the friend that makes sure every translation unit
still fits together.

## What fastidious is for

- **Another linter for Python.** It catches some of what mypy or pylint would warn
  about, and additionally complains when you lean on decisions that could have been
  made at compile time. fastidious is here to teach Python programmers to think like
  C++ programmers: *if a decision can be made at compile time, it should be.*
- **A bridge out of a prototype.** Python is often the ideal way to start a project.
  As it grows, C++ may become the better choice for code quality — fastidious is a way
  across.
- **A way to learn C++.** Take a piece of Python, transpile it, and read the output.
- **A way to explore the border between dynamic and static languages.** Which Python
  constructs are simply not suitable for translation?
- **Just an alternative runtime environment.**

## Related work

**[Shed Skin](https://github.com/shedskin/shedskin)** is the closest thing to a
predecessor, and has been compiling a restricted subset of Python to C++ for far longer
than this project has existed. Anyone interested in fastidious should look at it.

The projects share a premise — that a *restricted* Python is statically analysable, and
that C++ is where it should land — and then differ on nearly everything that follows:

| | Shed Skin | fastidious |
|---|---|---|
| **What the C++ is for** | a compilation artefact, on the way to a binary | the deliverable — code you read, review and maintain |
| **Where types come from** | inferred, by whole-program analysis | your annotations; what cannot be typed is refused |
| **Runtime** | a library reimplementing Python's semantics in C++ | `std::string`, `std::vector`, `std::optional`; a small header only where C++ has no equivalent |
| **On disagreement** | keep Python's behaviour | keep C++'s idiom, and write the difference down |
| **Goal** | speed | readability |

The clearest way to see the difference is the output. Shed Skin infers what it can and
generates C++ that *behaves* like your Python; fastidious makes you say what you mean
and generates C++ that *reads* like C++ — which is why it prints a `bool` as `1`, uses
block scope, and refuses a great deal of perfectly good Python rather than translate it
into something a C++ programmer would not have written.

So the two answer different questions. Shed Skin's is "can this Python run faster?".
fastidious's is "what would this look like if it had been written in C++?" — and if you
want the first, Shed Skin is both older and far more capable.

**[Cython](https://cython.org/)** and **[Nuitka](https://nuitka.net/)** are the two
you are most likely to reach for in practice, and both are mature, widely used, and
answer that first question properly.

- **Cython** is a superset of Python rather than a subset of it: you add type
  declarations to the code you already have, and it compiles to C — usually as a
  CPython extension module, so the fast part can sit inside an ordinary Python program.
- **Nuitka** compiles Python to C as well, and aims at *full* language compatibility
  rather than a restricted subset, producing standalone executables.

**None of the three produces code anyone is expected to read.** That is not a criticism
— it is what a compiler's output is for, and the generated C is dense with runtime calls
precisely because it is faithfully reproducing Python's semantics. It is simply the axis
fastidious is the odd one out on: if you want your Python to run faster, use one of
these; if you want to stop writing Python, fastidious is trying to hand you something
you can maintain afterwards.

Worth saying plainly: they are all far more complete than fastidious is, and likely to
stay that way. fastidious refuses far more than it accepts on purpose, and a program it
transpiles is one you could have written in C++ to begin with.

## How fastidious differs from Python

fastidious is a restricted subset of Python, and it deliberately departs from it in a
few places:

- **Block scope, not function scope.** A name declared inside an `if` or a loop does
  not outlive that block.
- **Fixed-width integers.** Python integers are arbitrary precision; a fastidious
  `int` is a C++ `int`. Where you need another type, say so with a directive comment:
  `count = 0  # fastidious_type: unsigned long`. **The spelling is C++'s own**, so the
  accepted names are `char`, `short`, `int`, `long`, `long long` and their `signed`
  and `unsigned` forms, `unsigned` alone for an `unsigned int`, plus `float`, `double`
  and `long double`. Note a `char` prints
  as a character, the way C++ prints one, where Python would print the number, and that
  the arithmetic comes with the type as well: negating an `unsigned int` holding 5
  prints 4294967291, where Python prints -5. Asking for a C++ type asks for how C++
  counts in it. `int()` and `float()` convert to the type the directive names,
  `a = int(5 / 2)  # fastidious_type: unsigned` being a `static_cast<unsigned>`, and so
  does a later `a = int(...)`.
  A literal too large for an `int` is generated as a `long long` rather than wrapped,
  and one too large for that is refused. Hex and binary literals are kept as written,
  with an `LL` where they are that wide; an octal one, `0o17`, is written in decimal,
  c++'s own `017` being too easily misread. Where a declaration or a `return` type names
  the type, the value has to fit what it says - so a number wider than an `int` needs
  the directive above, and is refused without it. What cannot be caught is arithmetic
  that overflows while the program runs: every value may fit its type and the result
  still not, which is what arbitrary precision means in Python and what fixed width
  costs here. `int()` of a float is the same: c++ leaves the conversion undefined where
  the type cannot hold the whole part, a negative one into an `unsigned` included, so a
  float written out is refused there, and one a run supplies cannot be checked.
- **Lines are at most 120 characters.** fastidious refuses a longer one before it
  parses anything, naming the line and its length. pylint reports the same thing as
  `C0301 line-too-long`, and the lint gate is given the same 120 — so a file fastidious
  accepts is a file the linters accept. Note the way under the limit is python's own:
  wrap the line inside brackets.
- **A keyword needs a space on each side.** `(count)is one` and `"alpha"not in words`
  run two words together, so fastidious refuses them and says which keyword it is. It
  asks this of every keyword that can stand beside an expression — `is`, `is not`, `in`,
  `not in`, `and`, `or`, `if`, `else` and `as`. Punctuation is a separate question and is
  left alone, so `count==one` is accepted. flake8 reports most of these as `E225`/`E275`;
  mypy and pylint say nothing at all, so this one is fastidious's own call.
- **No brackets round the whole of what follows a keyword.** `if (count == 1):` and
  `return (total)` are refused, as pylint's `C0325 superfluous-parens` refuses them, and
  so are the same brackets after `elif`, `while`, `del`, `assert`, `=` and `not`. Brackets
  over more than one line, or round an `and`, an `or` or a conditional expression, are
  left alone, as pylint leaves them.
- **Exceptions will never work the same way.**
- **No `if __name__ == "__main__"` boilerplate is required.** A function named `main`
  is enough. It may take no parameters and must return `None`.
- **`sys.argv[0]` is the program, not the script.** Python puts the path of the `.py`
  file there; the generated program puts the path of the executable, which is what
  `argv[0]` holds in C++. Everything else about `sys.argv` agrees — the count, and
  every argument after the first.
- **Strictness, as the name suggests.** Python is forgiving and tries to run your code
  even when it is odd. fastidious takes the opposite view: if the code is not exactly
  as expected, it says so. Docstrings on modules and public functions are required,
  for instance, and `pass` must stand alone in its block.
- **No global variables.** Global *constants* are fine.
- **A few things Python cannot express.** C++ has function overloading and Python does
  not, so fastidious allows it.
- **A bool prints as `1` or `0`**, the way C++ prints one, not as `True` or `False`.
  The generated code is meant to read as C++, not as translated Python.
- **A float inside a container prints the way C++ writes it.** On its own a whole float
  prints as Python writes one — `2.0` rather than `2`, so it stays distinguishable from
  the integer. Inside a list, set, tuple or dict the element is written as C++ writes
  it, so `[1.0, 2.5]` prints as `[1, 2.5]`. A list, set or dict here holds one type for
  all of its elements, where Python's holds whichever of `int` and `float` was written
  for each one, so by the time an element is printed there is nothing left saying which
  it was — and a list written `[3, 1, 0.2]` prints exactly as Python prints it for that
  same reason. **An element read back out is a float**, so from that same list the first
  element prints `3.0` where Python prints `3` — printing the whole container agrees only
  because writing an element as C++ writes it hides the same difference. **A tuple keeps
  a type per position and still cannot say**, because a position declared `float` may
  have been given a whole number: `(1, 2)` is what Python prints for a
  `tuple[float, float]`. As with a bool, the generated code is meant to read as C++.
- **A name nothing reads is refused**, whether it is a local in a function or a name in
  the `if __name__ == "__main__"` block — that block becomes the body of `main()`, so a
  name there is a local too. Write `_name` to say it is deliberately ignored, which
  generates `[[maybe_unused]]`; and a `_name` that *is* read is refused in turn, since
  it has stopped meaning what it says. Pylint asks for this inside a function (`W0612`)
  and not at module level, so the main-guard half is fastidious's own. A nested function
  is a local too, so one that nothing calls is refused the same way.
- **A function's name may only stand in front of its arguments.** Python treats a
  function as an ordinary value, so it can be printed, compared or bound to another
  name; C++ has no plain spelling for any of that here, and each shape means something
  else in the generated code — `alias = framed` reads as a conversion to the function's
  return type and `print(framed)` takes its address. Pylint asks for the comparison
  (`W0143`) and is content with the other two, so the rest is fastidious's own call.
- **An element is read through `at()`, and an index Python counts from the end raises.**
  `values[i]`, `text[i]` and `scores[key]` are generated as `.at(i)`, so an index past
  the end or a key that is not there throws where C++'s `[]` would read whatever lies
  at that address — and `scores["nosuch"]` would quietly create an entry. Assigning
  into a dict keeps `[]`, because `scores[key] = 1` puts the entry there in Python too.
  **An index written from the end is counted from the end**: `values[-1]` is the last
  element, as in Python, through a runtime helper that knows the size. A *computed*
  index that turns out negative is the exception and throws, because nothing while
  transpiling can tell that it will be negative. A dict is untouched either way —
  `scores[-1]` asks for the key `-1` rather than for a position.
- **The order a list's objects end in is the C++ standard library's choice.** Python
  frees a list's elements from the last to the first. C++ does not say in which order
  `~vector` destroys them, and the two implementations this has been run on disagree:
  libstdc++ destroys from the first to the last, where libc++ goes from the last to
  the first and so happens to agree with Python. So a class with a `__del__`, or an
  `__enter__`/`__exit__` pair, that **prints** as it ends may announce two objects left
  in a list in either order, and fastidious cannot promise which. A destructor that
  releases something rather than printing is unaffected: it runs exactly once on
  exactly the same objects whichever end is taken first. Such a list is also **built one
  object at a time**, a `reserve` and a `push_back` apiece, because a braced literal
  copies its elements out of an `std::initializer_list` and a class that ends has no
  copies to give: the literal is written where the list is given its name and nowhere
  else, and every object in it is built there.
- **`len()` counts bytes, where Python counts characters.** A Python `str` is a sequence
  of characters; the `std::string` fastidious generates is a sequence of bytes, so
  `len("héllo")` is 6 here and 5 there — the accented letter is two bytes in UTF-8.
  Printing is unaffected: the bytes reach the terminal exactly as Python's do. Counting
  characters would mean generating a loop that skips UTF-8 continuation bytes, which is
  not what `std::ssize` does and not what a C++ programmer reading the output expects.
- **Source is read as UTF-8, and a null byte is refused.** Python refuses both too, so
  this is not a place fastidious is stricter — but it is checked before anything is
  parsed, and a null character written as an escape (`'a\0b'`) is refused as well,
  because C++ reads one as the end of the string where Python goes on counting.
- **A line read from a file has no trailing newline.** Python's `for line in f` hands
  over the newline that ended the line; `std::getline`, which is what fastidious
  generates, consumes it as the separator. Code that goes on to strip the line — which
  is most of it — cannot tell the difference. The one place it is plainly visible is
  `line.endswith(...)`, which Python answers about a line that still ends in a newline.
- **`open()` is only allowed in a `with` statement.** `handle = open(name, ...)` is
  refused. Nothing closes such a file again at a moment the author chose: C++ closes it
  when the handle leaves scope, Python when the collector gets round to it. A `with` is
  what makes the two agree, and it is the shape C++ already has a name for — the
  destructor runs however the block is left, which is exactly the guarantee `__exit__`
  gives. **pylint asks for the same thing**, as `R1732 consider-using-with`.
  `tests/negative/files/open_without_with.py` holds the refusal, with the diagnostic
  it expects checked in beside it.
- **An object has to be given a name.** `Greeter("world")` on a line of its own is
  refused. C++ destroys such an object at the end of that very statement, so whatever
  the constructor set up is gone before the next line runs — and there is no way to
  write it that the project's own checks accept. Python runs it and both linters are
  content, so this is one of the places fastidious is stricter on the C++ argument
  alone. `tests/negative/keywords/class/object_built_and_dropped.py` holds the refusal.

[docs/global.md](docs/global.md) explains, in essay form, why global variables and
the `global` statement are rejected.

## Getting started

### Requirements

- bison 3.8.2 or later, cmake, flex **2.6.4 or later in the 2.6 series**, and python3
  **3.14.4 or later**
- **a C++26 compiler**: g++ 14 or later, or clang++ 19 or later
- **Boost headers** (`libboost-dev`), but only to build generated code that uses a
  dictionary. `fastidious::dict` is built on Boost.MultiIndex, which is header-only —
  nothing is linked, and the generated `CMakeLists.txt` asks for boost only when the
  program actually uses a dict

The full list, including the development tools, is in [docs/setup.md](docs/setup.md).

### Building the transpiler

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release .
cmake --build build --target fastidious --parallel $(nproc)
```

That leaves the transpiler at `build/fastidious`. The build also defines a second
target used only when working on fastidious itself, which `--target fastidious`
skips.

### Transpiling something

```sh
./build/fastidious --output-dir /tmp/out your_program.py
```

If you would rather start with something known to work, there are small examples in
`tests/regression/` — `hello_worlds/minimal.py` is the smallest.

That leaves a complete CMake project in `/tmp/out`, which you build as usual:

```sh
cd /tmp/out && cmake -B build . && cmake --build build
```

The result is an executable named after the input file.

## Project status

The project is young, and a lot of what makes Python pleasant is still missing.

**Works today:** classes with methods, attributes and `@staticmethod`,
a class derived from one other, built through `super().__init__(...)`,
overriding a method, and calling the base's version with `super()` or
through the class, as in `Animal.speak(my_dog)`,
printing an object through its `__str__` or `__repr__`, which becomes the
class's `operator<<` - a `__repr__` beside a `__str__` becomes a `repr()` method,
which is what a printed container writes its elements with -
functions with type annotations, a function nested in another, which becomes a
lambda held in a local and captures by reference what it uses of the function
around it - so `nonlocal` asks nothing more of the c++ - `if`/`elif`/`else`, `while`, `break`,
`continue`, `pass`, f-strings with format specifications and `!r` and any expression
in a placeholder, lists (`del v[i]`, `+` joining two into a new one, and `+=` or `extend()`
extending one in place with a list or a tuple), a slice of a list or a str, its bounds
counting from the end and known only while running included, with or without a step,
and a list's slice assigned to or deleted, sets, tuples,
dicts (`.items()`, `.keys()`, `.values()`, `del d[k]`), `for` over any of them
as well as over strings, `range` and an open file, `for a, b in` a dict's `.items()` or
tuples, a name to each part, `for a, b in zip(xs, ys)` over lists as `std::views::zip`,
`for i, x in enumerate(xs)` as the same over `std::views::iota(0)` and the list, and
`a, b = pair`, which becomes a structured binding for new names and
`std::tie` for names that hold a value already - `a, b = b, a` being `std::swap`, and
new names given a tuple written out, `a, b = 0, 1`, a declaration each -
`**`, `/`, `//` and `%` (rounding as python rounds), the bitwise `&`, `|`, `^`, `~`, `<<`
and `>>`, the augmented assignment of every arithmetic and bitwise operator but `**`, into
a name, an attribute or an element whose index is a name or a literal, `in` and
`not in`, `is`, `<`, `<=`, `>` and `>=` between two numbers or two strs,
`and` and `or`, as a condition and as the operand they answer,
a chained comparison such as `0 <= x < 10`, as two comparisons joined by `&&` where
the middle is a name, an attribute or such an element,
`a if condition else b`, which becomes `?:` where both branches answer one type,
keyword arguments that name the parameter they already stand in front of,
`print()`'s `end=` and `sep=`,
`with` — over a file for reading or writing, and over a context manager of
your own, whose `__enter__` becomes the constructor and `__exit__` the
destructor, with or without `as` — exceptions, `raise` and `try`/`except`, which become `throw`
and a `catch` by const reference, for a class derived from `Exception`,
`ValueError`, `IndexError` or `ZeroDivisionError` and for those four themselves, and `finally`,
which runs from the destructor of a guard declared before the `try` —
`assert`, as a `static_assert` where the condition reads only constants and
as `assert()` from `<cassert>` otherwise,
a generator declared `-> Iterator[T]`, which becomes a coroutine returning
`std::generator<T>` with `yield` as `co_yield`, walked by a `for` loop - where the
standard library has `std::generator`, which libc++ on FreeBSD and macOS does not yet -
a parameter declared `Callable[[A], R]`, which becomes a c++26 `std::function_ref` and
takes a function, a nested function or a lambda, and a function returning one, as a
`std::copyable_function` that copies what it captures - where the standard library has
those, as libstdc++ does from g++ 16 and libc++ does not yet -
`sorted()` and `list.sort()` with a `key=` - a lambda, a function, `len` or `str`, which
become a c++ projection - and `reverse=True`, both as stable as python's sort,
`min()` and `max()` of a container or of values side by side, with a `key=` too,
`abs()` as `std::abs`, `sum()`, `any()` and `all()` of a list or a set,
a generator expression over a list, a set, a dict, its `items()`, a `range()`, a `zip()` or an
`enumerate()`, with an
`if` or several or without and unpacking tuples or items into names, handed
to `sum()`, `any()`, `all()`, `min()`, `max()` or `str.join()` - each becomes the c++
algorithm that does the same, such as `std::ranges::any_of` or `fold_left` over a filter and
a transform - and a list, set or dict comprehension over the same, as `std::ranges::to` of
those views, or a dict's constructor from a range, either with several `for`s, flattened
by `std::views::join`, or inside another,
`int()`, `float()` and `round()` of a number or a str, `ord()` and `chr()`, `str()` and `repr()` of one value,
`startswith`/`endswith` (of one prefix or a tuple of them), `strip` and its halves, `upper`,
`lower`, `find`, `index`, `count`, `replace`, `split`, `join` and the `is*()` questions (for
ASCII), the list methods `append`, `extend`, `insert`, `pop`, `remove`, `index`, `count`,
`sort`, `reverse`, `copy` and `clear` (the last two of a set and a dict too), an empty
container being false
(an optional too, when what it holds is), a subscript of anything that has elements - a
name, a literal such as `"abc"[i]`, a call such as `line.split()[0]` or another subscript
such as `grid[1][0]` - read with `at()`, which raises as python does, and an element of
an element written into, as in `grid[0][1] = value`,
`str | None` as `std::optional` with `is None` and a `None` default, checked on a name or
on an attribute reached through one, an attribute declared
with an annotation, as in `self.squares: list[str] = []`, `copy.deepcopy()` as
a c++ copy, and `copy.copy()` where what it copies holds nothing that can change (a
shallow copy shares the lists inside, which a c++ copy does not), `import`
(fastidious follows the import graph and transpiles the whole project),
comments carried through to the output, and generated code that compiles
cleanly under `-Wall -Wextra -Werror` and passes cppcheck.

**Not yet:** `f.read()` and the rest of the file methods, binary and `+` file
modes, an `__exit__` that reads or swallows the exception, the rest of
python's own exceptions, a generator anywhere but in a `for` loop, `yield from`,
a generator expression anywhere else, a comprehension over anything else,
a nested function that calls itself or is a generator,
`async` and `await`, which are to be written with c++26's `std::execution` once a
standard library ships it,
every decorator but `@staticmethod`, deriving from more than one class,
a slice of a tuple, deleting an element of an element,
ordering lists, tuples
and objects, joining two tuples, repeating a tuple, the difference of
two sets, and most of the standard library.

If fastidious refuses something you expected it to handle, that is worth reporting —
see below.

## Reporting what does not work

fastidious refuses far more than it accepts at this stage, and a refusal should always
come with an explanation of what it objected to and where. If you get a crash, a
silent failure, or a diagnostic that does not tell you enough to act on, that is worth
an issue — a confusing message is treated as a defect here, not a detail.

Generated C++ that does not compile is likewise a bug, not something to work around.

**Please reproduce it with a debug build before reporting.** A release build has its
assertions compiled out, so an internal error can pass unnoticed or surface later as
something confusing; a debug build stops at the point where the assumption actually
broke, which is the difference between a useful bug report and a puzzling one.

```sh
cmake -B build_debug -DCMAKE_BUILD_TYPE=Debug .
cmake --build build_debug --target fastidious --parallel $(nproc)
./build_debug/fastidious --output-dir /tmp/out your_program.py
```

Include the Python that triggered it — cut down as far as it still reproduces — and
what fastidious printed.

## Contributing

Bug reports and pull requests are welcome, especially from anyone running a Unix other
than Linux. See [CONTRIBUTING.md](CONTRIBUTING.md) to get started.

## License

fastidious is free software, licensed under the **GNU General Public License version
3**. The full text is in [LICENSE](LICENSE).

This program is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
PARTICULAR PURPOSE. See the GNU General Public License for more details.

**The GPL covers fastidious itself, not the C++ it writes for you.** The output is
your own code, derived from your own Python, and you may license it as you please.

To make that unconditional rather than a matter of interpretation, the small runtime
headers that fastidious copies into a generated project — everything under
[`usr/include/fastidious/`](usr/include/fastidious) — are licensed separately under
the **MIT License**, not the GPL. They are the only fastidious code that ends up
inside your program, and MIT asks nothing of you beyond leaving their notice in
place, which it is, at the top of each one.
