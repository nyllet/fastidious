"""Verify that a float is not looked up in a set of int

python answers False for 1.5 in {1, 2}. A std::unordered_set<int> looks it up as an
int, turning 1.5 into 1, and answers true.

The expected diagnostic is checked in beside this file.
"""
import sys


def main() -> None:
    """Look a fraction up"""
    counts = {len(sys.argv), 2}
    fraction = 0.5 + len(sys.argv)
    if fraction in counts:
        print("found")


if __name__ == '__main__':
    main()
