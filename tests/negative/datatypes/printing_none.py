"""Printing a bare None

**python accepts this** and writes the word `None`; pylint is content too, at 10.00/10.

fastidious refuses it. c++ has no value meaning 'nothing' to stream, and the nearest
thing - an empty `std::optional` - is not what was written. Spelling it out as the text
"None" would be pretending the translation exists:

    None cannot be printed. A variable declared 'T | None' may be printed once it has
    been checked with 'is not None'

**A variable that may be absent is the same question one step along**, and is refused
until something has established that it holds a value - see
tests/regression/keywords/using_a_checked_optional.py. The difference is that there the
absence is a state the program can rule out, where a written None never holds anything.

Accepting it would generate `std::cout << std::nullopt`, which does not compile: a
silent acceptance rather than a refusal, with the complaint arriving from c++.
"""


def main() -> None:
    """Print nothing at all"""
    print(None)


if __name__ == '__main__':
    main()
