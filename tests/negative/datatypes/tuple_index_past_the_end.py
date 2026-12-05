"""A tuple index past the end is an error before the program runs

A tuple has a fixed width and fastidious knows it, so asking for element 5 of a tuple
of 2 is caught while transpiling.

**mypy catches it too** - `Tuple index out of range [misc]` - so this is not a place
fastidious is stricter than its linters, only one where it agrees with the stricter of
them. The python *interpreter* accepts the file and raises IndexError when the line is
reached; the difference is when the mistake is reported, not whether it is one.
"""


def main() -> None:
    """Ask for an element that is not there"""
    pair: tuple[int, str] = (1, "one")
    print(pair[5])


if __name__ == '__main__':
    main()
