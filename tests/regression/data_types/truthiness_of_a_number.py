"""A number is false when it is zero

python's rule for a number, where tests/regression/data_types/truthiness.py covers the
containers. c++ converts a number to bool on its own, so `if count:` needs nothing -
but `not count` is the interesting half: written as `!count` it asks a c++ compiler to
read arithmetic as a truth value, and gcc objects to `!(a * b)` outright, suggesting
`!(a && b)` as what was surely meant. Asking whether the number is zero is both what
python means and what a c++ programmer would write.

**Recognised during lowering**, like the container half: `cloneAsIr()` builds the
comparison out of ir the code generator already prints, so codegen keeps its plain `!`
for every other operand. A bool is deliberately left to `!`, already being the question
rather than a number standing in for one.

**The spelling is the subject and running cannot show it** - `!count` and `count == 0`
answer the same for every value - so truthiness_of_a_number.expected-cpp is what shows
which one was written.

Nothing here may be a constant: cppcheck runs over the generated c++ with
`--enable=all`, follows a call into the function it calls, and folds a condition it can
work out into `knownConditionTrueFalse`, which fails the suite. The numbers are derived
from the argument count instead, which nothing can work out before the program runs.
"""

import sys


def main() -> None:
    """Ask two numbers whether they are zero, both ways round"""
    empty = len(sys.argv) - 1
    filled = len(sys.argv) + 2
    if not empty:
        print("empty is zero")
    if not filled:
        print("filled is zero")
    if empty:
        print("empty is not zero")
    if filled:
        print("filled is not zero")


if __name__ == '__main__':
    main()
