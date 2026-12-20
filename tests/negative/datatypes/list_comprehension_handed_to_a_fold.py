"""A list comprehension handed to sum(), max(), any() or all()

A list is built only to be walked once, where a generator expression would be walked as it
is made. pylint says the same, R1728 consider-using-generator and R1729 use-a-generator.
"""
import sys


def main() -> None:
    """Fold lists that need not have been built"""
    values: list[int] = [len(sys.argv), 2]
    print(sum([value * 2 for value in values]))
    print(max([value * 2 for value in values]))
    if any([value > 1 for value in values]):
        print("some are above one")


if __name__ == '__main__':
    main()
