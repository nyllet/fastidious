"""Calling a name that holds a value rather than a function

python raises TypeError when the line runs and mypy refuses it: "Point" not callable.
"""


class Point:
    """A class with no __call__"""


def main() -> None:
    """Call an object, an int and a str"""
    point = Point()
    point("p")
    count = 5
    count()
    name = "x"
    name()


if __name__ == '__main__':
    main()
