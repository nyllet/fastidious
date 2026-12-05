"""Sorting a list in place

`values.sort()` orders the list itself and answers nothing, where `sorted(values)`
answers a new one and already works. c++ spells the in-place half `std::ranges::sort`,
so this is a name for the lowering table and the `<algorithm>` include travelling with
it rather than a piece of design.

The two are not the same call and both are wanted: a program that sorts a list it owns
has no use for a copy.

What it waits for: `sort` in the list method table beside `append` and `pop`, answering
None as python does, and a receiver that is a name - nothing written out on the spot has
a list left to sort afterwards.
"""


def main() -> None:
    """Sort a list in place and read it back"""
    values = [3, 1, 2]
    values.sort()
    print(values[0])
    print(values[2])


if __name__ == '__main__':
    main()
