"""Verify that a list is not given an element its type cannot hold

python lets a list hold anything, and mypy refuses what its declaration does not
allow. A std::vector<int> would take 3.5 as 3.

The expected diagnostic is checked in beside this file.
"""
import sys


def main() -> None:
    """Append a float to a list of int"""
    counts = [len(sys.argv), 2]
    counts.append(3.5)
    print(counts)


if __name__ == '__main__':
    main()
