"""A comparison chained across more than two operands

python reads `low <= value < high` as `low <= value and value < high`, with `value`
worked out once, and so does fastidious: each link becomes a comparison of its own and
the links are joined by `&&`, which stops at the first that fails as python does. The
middle of a link is read twice in the c++, which is exact for a name, an attribute or
an element at an index that is one of those or a literal; anything else is refused, in
tests/negative/datatypes/chained_comparison.py.

Every comparison chains, `==` and `in` included, and a chain may be as long as it
likes. Brackets end one: `(a == b) == c` compares what `a == b` answered, in python and
in the c++, in tests/regression/data_types/comparison_of_a_bracketed_comparison.py.

The values come from the argument count so that no condition is one cppcheck can fold,
which it refuses in a generated project.
"""

import sys


class Window:
    """A range of accepted values"""

    def __init__(self, low: int, high: int) -> None:
        """Remember the bounds"""
        self.low = low
        self.high = high

    def holds(self, value: int) -> bool:
        """Whether the value is inside, the bounds being attributes"""
        return self.low <= value < self.high

    def is_sane(self) -> bool:
        """Whether the bounds are in order, an attribute in the middle"""
        return 0 <= self.low < self.high


def describe(value: int) -> str:
    """Say where a value falls"""
    if 0 <= value < 10:
        return "a digit"
    if 10 <= value < 100:
        return "two digits"
    return "more"


def say(holds: bool, what: str) -> None:
    """Print what holds, or that it does not"""
    print(what if holds else "not " + what)


def main() -> None:
    """Ask that every link of a chain holds"""
    given = len(sys.argv)
    middle = given * given
    right = 1
    if given == middle == right:
        print("all three are equal")
    else:
        print("they are not all equal")
    for value in [given, given + 41, given + 499]:
        print(describe(value))
    beyond = middle + 1
    say(0 < given < beyond < 3, "a chain of three links")
    say(given > middle >= right, "greater, then at least")
    window = Window(given, given + 5)
    say(window.holds(given + 2), "held by the window")
    say(window.is_sane(), "a sane window")
    inside = given + 2
    say(window.low < inside < window.high, "inside the bounds")
    bounds = [given, inside, given + 5]
    say(bounds[0] < bounds[given] < bounds[-1], "an element in the middle")


if __name__ == '__main__':
    main()
