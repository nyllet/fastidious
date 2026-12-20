"""A comprehension unpacking lists into names

c++ unpacks with a structured binding, which has to know while compiling how many parts
there are, and only a run knows how long a list is. mypy accepts it.
"""
import sys


def main() -> None:
    """Add up the two halves of each row"""
    rows = [[len(sys.argv), 2], [3, 4]]
    print([left + right for left, right in rows])


if __name__ == '__main__':
    main()
