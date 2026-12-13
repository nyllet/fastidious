"""Verify that lists of lists of different element types are not compared yet

python answers True for [[1.0]] == [[1]]. std::ranges::equal compares the inner lists
with ==, which c++ does not have between a std::vector<double> and a
std::vector<int>.

The expected diagnostic is checked in beside this file.
"""
import sys


def main() -> None:
    """Compare two grids"""
    given = len(sys.argv)
    floats = [[1.0 * given]]
    ints = [[given]]
    if floats == ints:
        print("equal")


if __name__ == '__main__':
    main()
