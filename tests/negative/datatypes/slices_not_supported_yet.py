"""Slices that are not written yet

Valid python, and mypy --strict and pylint accept every line. A slice with a step
is not written yet. A tuple's slice is a tuple of its own width, which the bounds
decide, so it would need them known while transpiling.
"""


def main() -> None:
    """Slice in each shape that is not written yet"""
    numbers = [1, 2, 3]
    print(numbers[::2])
    print((1, 2, 3)[1:])


if __name__ == '__main__':
    main()
