"""An int passed where a float is declared, which both languages promote

The rule that refuses an argument its parameter cannot hold has an accepting side, and
this is it: python promotes an int to a float and c++ does the same, so this call has
to go on being accepted. Nothing else in the suite declares a float parameter at all,
so without this file only the refusing half of that rule would ever be measured -
`tests/negative/functions/argument_of_the_wrong_type.py` is the other half.

The value comes from `len(sys.argv)` so that nothing here is a constant cppcheck can
fold away. A half is added to it because a whole float prints as `1` from c++ and
`1.0` from python, which is a different question from the one this test asks.
"""

import sys


def scaled(ratio: float) -> float:
    """Answer half a step past the ratio"""
    return ratio + 0.5


def main() -> None:
    """Pass a whole number where a float is declared"""
    print(scaled(len(sys.argv)))


if __name__ == '__main__':
    main()
