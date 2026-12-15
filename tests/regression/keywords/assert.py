"""assert, as a static_assert wherever c++ can check it while compiling

A condition made only of what is written out and of constants, at module level or
declared in the function, is known before the program runs, so the compiler checks it
and a false one is a build that fails rather than a program that stops. Everything
else waits for the run, as assert() from <cassert>: a message rides along as
'&& "message"', which is always true and appears in the report when the check fails.

'assert x is not None' narrows an optional for the rest of the block, as mypy reads it.

NDEBUG takes every assert() away, as python -O does, and with it the one read of a name
only an assert reads - so that name is declared [[maybe_unused]], and a Release build
with -Werror still compiles.

Which assert becomes which is the subject, so the generated c++ is pinned beside this
file.
"""
import sys

LIMIT = 10
GREETING = "hello"
assert LIMIT > 5
assert LIMIT * 2 == 20, "twice the limit"
assert GREETING == "hello"


def halve(number: int) -> float:
    """Half of a number that is not negative"""
    assert number >= 0, "a number to halve"
    return number / 2


def show(words: list[str], fallback: str | None) -> None:
    """The first word, or the fallback"""
    assert words or fallback is not None, "something to show"
    if words:
        print(words[0])
        return
    assert fallback is not None
    print(fallback)


def check_all(numbers: list[int], limit: int) -> None:
    """Check every number against a limit that only the asserts read"""
    for number in numbers:
        assert number < limit, "under the limit"
    print(len(numbers))


def main() -> None:
    """Assert things known while compiling, and things known only while running"""
    width = 4
    height: int = 3
    assert width > height, "wider than high"
    assert width * height == 12
    arguments = sys.argv
    assert arguments
    assert len(arguments) >= 1, "the program's own name"
    print(halve(width))
    show(["one"], None)
    empty: list[str] = []
    show(empty, "two")
    check_all([1, 2], 3)


if __name__ == '__main__':
    main()
