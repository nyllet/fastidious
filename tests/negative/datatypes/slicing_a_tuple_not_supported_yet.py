"""A slice of a tuple, which is not written yet

Valid python, and mypy --strict and pylint accept it. A tuple's slice is a tuple
of its own width, which the bounds and the step decide, so it would need all
three known while transpiling.
"""


def main() -> None:
    """Slice a tuple"""
    print((1, 2, 3)[1:])


if __name__ == '__main__':
    main()
