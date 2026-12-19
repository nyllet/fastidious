"""Bitwise operators python refuses, and those fastidious has no c++ for yet

python raises for a float under `&` or `~`, and for a shift by a negative count
written out; each is refused in python's words. `~` on a bool is deprecated in python,
answering the int rather than its negation, so it is refused in the words of python's
DeprecationWarning.

`|` between two sets is their union and between two dicts a merge, which python
understands and c++ has no operator for, so those are refused as not done yet.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Use each bitwise operator on what it cannot take"""
    ratio = 1.5
    flag = True
    count = 3
    seen = {1}
    ages = {'a': 1}
    print(ratio & count, ~flag, ~ratio, count << -1)
    print(seen | seen, ages | ages)


if __name__ == '__main__':
    main()
