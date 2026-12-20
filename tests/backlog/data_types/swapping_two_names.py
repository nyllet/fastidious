"""Two names swapped, and given new values from a tuple

NOT SUPPORTED YET. fastidious rejects this with

    syntax error, unexpected COMMA

Two things are missing. A tuple written without brackets on the right of `=` does not
parse, and unpacking into names that already hold a value is refused, since it is
`std::tie(first, second) = ...` in c++ rather than the structured binding a new name
gets. For a swap `std::swap(first, second)` is what a c++ programmer would write.
"""
import sys


def main() -> None:
    """Swap two names, then give them new values"""
    first = len(sys.argv)
    second = first + 1
    first, second = second, first
    print(first, second)
    first, second = first * 2, second * 2
    print(first, second)


if __name__ == '__main__':
    main()
