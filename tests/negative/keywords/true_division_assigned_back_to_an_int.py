"""An int divided in place with /=

`/` is true division and answers a float, so `count /= 2` would make an int a float.
mypy refuses it as an incompatible assignment, and so does fastidious: a c++ variable
keeps the type it was declared with. `//=` keeps an int an int.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Halve a count with true division"""
    count = 4
    count /= 2
    print(count)


if __name__ == '__main__':
    main()
