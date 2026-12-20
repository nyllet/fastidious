"""A later for of a comprehension walking with the name an earlier one walks with

python lets the later name replace the earlier one from there on. Each for is a lambda
inside the one before, so in c++ the later parameter would hide the earlier one, which
-Wshadow refuses.
"""
import sys


def main() -> None:
    """Flatten a grid, reusing the name"""
    size = len(sys.argv)
    grid = [[size, 2], [3]]
    print([row for row in grid for row in row])


if __name__ == '__main__':
    main()
