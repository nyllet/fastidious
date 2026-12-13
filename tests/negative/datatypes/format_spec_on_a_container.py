"""Verify that a container is not given a format spec

python raises TypeError, "unsupported format string passed to list.__format__".

The expected diagnostic is checked in beside this file.
"""
import sys


def main() -> None:
    """Pad a list"""
    counts = [len(sys.argv), 2]
    print(f"{counts:>10}")


if __name__ == '__main__':
    main()
