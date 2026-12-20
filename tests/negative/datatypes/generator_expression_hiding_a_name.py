"""A generator expression walking with a name the function already has

python gives a generator expression a scope of its own, so the name it walks with is
another variable. In c++ it is the parameter of a lambda, which hides the local, and
-Wshadow refuses that. pylint says W0621 of the same thing done by a function.
"""
import sys


def main() -> None:
    """Walk with a name already taken"""
    values: list[int] = [len(sys.argv), 2]
    value = len(sys.argv) * 100
    print(sum(value * 2 for value in values), value)


if __name__ == '__main__':
    main()
