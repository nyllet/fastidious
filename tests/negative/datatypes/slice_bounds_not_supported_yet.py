"""Slices whose bounds are not written out yet

Valid python, and mypy --strict and pylint accept every line. A bound written as a
whole number that is not negative is known while transpiling, and that is all
fastidious writes so far. One counted from the end, or one only the running
program knows, has to be worked out while it runs, and so has a step. A tuple's
slice is a tuple of its own width, which the bounds decide.
"""
import sys


def main() -> None:
    """Slice in each shape that is not written yet"""
    numbers = [1, 2, 3]
    count = len(sys.argv)
    print(numbers[-1:])
    print(numbers[:count])
    print(numbers[::2])
    print((1, 2, 3)[1:])


if __name__ == '__main__':
    main()
