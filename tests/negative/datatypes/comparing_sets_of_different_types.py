"""Verify that two sets of different element types are not compared yet

python answers True for {1.0, 2.0} == {1, 2}. A set is a std::unordered_set here,
which has no == for another element type, and no order to walk two of them side by
side in.

The expected diagnostic is checked in beside this file.
"""
import sys


def main() -> None:
    """Compare two sets"""
    given = len(sys.argv)
    floats = {1.0 * given, 2.0}
    ints = {given, 2}
    if floats == ints:
        print("equal")


if __name__ == '__main__':
    main()
