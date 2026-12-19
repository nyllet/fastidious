"""Verify the arguments of list.sort(), min() and max() that python or c++ refuses

python refuses a positional argument to list.sort() and a min() of nothing. A list built
on the spot is sorted and never read again, which python runs and fastidious refuses as
the dead code it is. Values given side by side become one std::initializer_list, which
holds one type, so an int beside a float is refused, where python answers whichever it
picked as the type it was.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Order a few numbers in ways fastidious cannot write"""
    numbers = [3, 1, 2]
    numbers.sort(1)
    [3, 1].sort()
    print(min(), max(1, 2.5))


if __name__ == '__main__':
    main()
