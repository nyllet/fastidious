"""A comprehension as what a later for of another one walks

Not supported yet, as one inside another's element is not: the inner one's lambdas would
sit inside the lambda the earlier for becomes.
"""
import sys


def main() -> None:
    """Double every cell of a grid on the way"""
    size = len(sys.argv)
    grid = [[size, 2], [3]]
    print([cell for row in grid for cell in [value * 2 for value in row]])


if __name__ == '__main__':
    main()
