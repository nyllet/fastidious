"""A subscript of an int and of a set, which have no elements to read

    'int' object is not subscriptable
    'set' object is not subscriptable

python raises a TypeError for both while running, and mypy refuses both. A set has
elements but no order, so there is no position to read; c++ has no subscript for a
std::unordered_set or an int either, and fastidious refuses rather than write c++
that does not compile.

The expected diagnostics are checked in beside this file.
"""
import sys


def main() -> None:
    """Subscript what has no elements"""
    count = len(sys.argv)
    tags = {"a", str(count)}
    print(count[0])
    print(tags[0])
    print((count + 1)[0])


if __name__ == '__main__':
    main()
