"""An optional that has been checked can be used as the value it holds

std::optional has no arithmetic, no concatenation and none of a str's methods of its
own, so each of these positions has to reach the value: without that,
`answer + 1` is *no match for operator+*, `word.strip()` is
*'std::optional<std::string>' has no member named strip*, and an optional index is
*no matching function for at()*. They go through `value()`, which is the faithful
spelling as well as the safe one - it throws on the statement python raises TypeError
on, rather than reading a value that is not there.

A comparison is deliberately left wrapped, and the last two conditions are what pin
that: `std::optional<int> == int` is valid c++ and answers false for an absent one,
which is exactly what python answers for `None == 1`. Unwrapping it would turn a
question both languages answer quietly into an exception. The answers are printed as
words rather than as the bool itself, a bool being written `True` by python and `1`
here.

`doubled` is the third way a check can be written and the one most python is: an
early return leaves what follows reachable only where the value is there, so the proof
outlives the branch that made it.

Everything is reached through `len(sys.argv)` so that nothing here is a constant
cppcheck can fold away, and both branches print, so the file says what it did rather
than only that it finished.
"""

import sys


def lookup(wanted: int) -> int | None:
    """Answer the number when it is the one we know, and None when it is not"""
    if wanted == 1:
        return wanted
    return None


def padded(wanted: int) -> str | None:
    """Answer a padded word when it is the one we know, and None when it is not"""
    if wanted == 1:
        return "  one  "
    return None


def doubled(wanted: int) -> int:
    """Double what the lookup answered, guarding against the empty one"""
    found = lookup(wanted)
    if found is None:
        return 0
    return found * 2


def main() -> None:
    """Use a checked optional in every position c++ needs the value for"""
    answer = lookup(len(sys.argv))
    word = padded(len(sys.argv))
    values = [10, 20, 30]
    if answer is not None:
        print(answer + 1)
        print(answer * 3)
        print(-answer)
        print(values[answer])
    else:
        print('nothing to add to')
    if word is not None:
        print(word.strip())
        print(word.strip() + '!')
    else:
        print('nothing to strip')
    print(doubled(len(sys.argv)))
    if answer == 1:
        print('it is the one we know')
    if answer == 99:
        print('it is ninety nine')
    else:
        print('it is not ninety nine')


if __name__ == '__main__':
    main()
