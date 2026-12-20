"""Two names swapped, and given new values from a tuple

`first, second = second, first` is a swap, and c++ says so: `std::swap(first,
second);`. Any other tuple given to names that already hold a value is
`std::tie(first, second) = ...`, which builds the whole tuple before assigning any of
it, as python does - so `first * 2, second * 2` reads both names before either changes.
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
