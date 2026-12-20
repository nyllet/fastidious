"""A list comprehension inside the element of another

Not supported yet: the inner one's lambdas would sit inside the outer one's, and what each
captures has not been worked out.
"""
import sys


def main() -> None:
    """A table of products"""
    count = len(sys.argv) + 2
    print([[row * column for column in range(count)] for row in range(count)])


if __name__ == '__main__':
    main()
