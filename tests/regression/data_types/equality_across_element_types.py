"""Two containers of different element types compared with == and !=

python compares [1.0, 2.0] with [1, 2] element by element and answers True. c++ has no
== between a std::vector<double> and a std::vector<int>, so two lists of different
element types are compared with std::ranges::equal. Two tuples compare element by
element in c++ already.

Two dicts are equal when they hold the same keys with equal values, in whatever order
they were inserted, and one holding floats compares its values with one holding ints
as numbers. fastidious::dict answers that in its operator==.

The spelling of the comparisons is the subject, so the generated c++ is pinned beside
this file.
"""
import sys


def lists(given: int) -> None:
    """Compare a list of floats with lists of ints"""
    floats = [1.0 * given, 2.0]
    ints = [given, 2]
    if floats == ints:
        print("the lists are equal")
    if floats != [given, 3]:
        print("the lists differ")


def dicts(given: int) -> None:
    """Compare dicts inserted in another order, and holding another type of value"""
    counts = {"x": given, "y": 2}
    reordered = {"y": 2, "x": 1}
    if counts == reordered:
        print("the dicts are equal")
    weights = {"x": 1.0 * given, "y": 2.0}
    if counts == weights:
        print("an int and a float value are equal")
    if counts != {"x": 3}:
        print("the dicts differ")


def main() -> None:
    """Compare containers that python finds equal although their types differ"""
    given = len(sys.argv)
    lists(given)
    dicts(given)
    pair = (1.0 * given, "x")
    if pair == (given, "x"):
        print("the tuples are equal")


if __name__ == '__main__':
    main()
