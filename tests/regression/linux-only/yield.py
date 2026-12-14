"""A function that yields, walked by a for loop

python makes a function that yields into a generator; c++ makes one that co_yields into
a coroutine, and std::generator is the coroutine type a range-for walks. A bare return
ends one early, as co_return.

A coroutine outlives the call that made it, so it takes its parameters by value: a
reference could be left pointing at an argument that has gone (C++ Core Guidelines
CP.53). That is why a str and a list are copied here, where a plain function takes
them by const reference.

The signatures are the subject, so the generated c++ is pinned beside this file.
"""
import sys
from collections.abc import Iterator


class Countdown:
    """Counts down from where it starts"""

    def __init__(self, start: int) -> None:
        """Remember where to start"""
        self.start = start

    def steps(self) -> Iterator[int]:
        """Each step down to one"""
        current = self.start
        while current > 0:
            yield current
            current -= 1


def count_up(limit: int) -> Iterator[int]:
    """Count from zero to just below the limit"""
    number = 0
    while number < limit:
        yield number
        number += 1


def words_until_empty(last: str, words: list[str]) -> Iterator[str]:
    """Each word, stopping at an empty one, then the last word and 'done'"""
    for word in words:
        if not word:
            return
        yield word
    yield last
    yield "done"


def first_letters(words: list[str]) -> Iterator[str]:
    """The first letter of each word"""
    for word in words:
        yield word[0]


def main() -> None:
    """Walk each generator"""
    for number in count_up(3):
        print(number)
    countdown = Countdown(2)
    for step in countdown.steps():
        print(step)
    for word in words_until_empty("tail", ["alpha", "beta"]):
        print(word)
    for word in words_until_empty(sys.argv[0], ["gamma", "", "delta"]):
        print(word)
    for letter in first_letters(["xray", "yankee"]):
        print(letter)


if __name__ == '__main__':
    main()
