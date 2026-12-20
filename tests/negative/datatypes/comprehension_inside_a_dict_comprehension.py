"""A list comprehension as the value of a dict comprehension

Not supported yet, as a comprehension inside any other is not: the inner one's lambdas
would sit inside the outer one's, and what each captures has not been worked out.
"""
import sys


def main() -> None:
    """Map each name to the names longer than it"""
    names: list[str] = ["ann", "bo"] * len(sys.argv)
    print({name: [other for other in names if len(other) > len(name)] for name in names})


if __name__ == '__main__':
    main()
