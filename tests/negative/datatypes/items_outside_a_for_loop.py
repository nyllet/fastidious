"""Verify that '.items()' is walked by a for loop

python answers a view of the pairs, which a for loop walks. fastidious lowers it as
what a for loop walks, and has nothing for it to become anywhere else.

The expected diagnostic is checked in beside this file.
"""
import sys


def main() -> None:
    """Keep the pairs of a dict"""
    counts = {"x": len(sys.argv)}
    pairs = counts.items()
    print(pairs)


if __name__ == '__main__':
    main()
