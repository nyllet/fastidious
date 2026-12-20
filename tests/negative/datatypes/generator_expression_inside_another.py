"""A generator expression inside the element of another

Not supported yet: the inner one's lambda would sit inside the outer one's, and what each
captures has not been worked out.
"""
import sys


def main() -> None:
    """Sum a sum"""
    values: list[int] = [len(sys.argv), 2]
    print(sum(sum(inner for inner in values) * outer for outer in values))


if __name__ == '__main__':
    main()
