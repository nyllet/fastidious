"""Sorting a list in place

`values.sort()` orders the list itself and answers nothing, where `sorted(values)`
answers a new one. c++ spells the in-place half `std::ranges::sort`, with no runtime
header. The two are not the same call and both are wanted: a program that sorts a list
it owns has no use for a copy.
"""


def main() -> None:
    """Sort a list in place and read it back"""
    values = [3, 1, 2]
    values.sort()
    print(values[0])
    print(values[2])


if __name__ == '__main__':
    main()
