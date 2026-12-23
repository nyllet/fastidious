"""Writing into an element of an element

NOT SUPPORTED YET. fastidious rejects this with

    assigning to an element of an element, as in 'grid[0][1] = value', is not
    supported yet

Reading `grid[0][1]` works. Writing through it is what is missing: the assignment,
the augmented assignment and del all expect a name or an attribute to hold the
subscript, and a subscript of a subscript is neither. c++ writes it as python does.
"""
import sys


def main() -> None:
    """Change one number of a grid"""
    grid = [[1, 2], [3, 4]]
    grid[0][1] = len(sys.argv)
    grid[1][0] += 10
    print(grid)


if __name__ == '__main__':
    main()
