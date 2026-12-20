"""A lambda whose parameter is spelled like a name the function already has

python gives a lambda a scope of its own, so the parameter is another variable. In c++
the parameter hides the local, and -Wshadow refuses that. pylint says W0621 of the same
thing done by a function.
"""
import sys


def main() -> None:
    """Sort by a key whose parameter is a name already taken"""
    values: list[int] = [len(sys.argv), 2]
    value = len(sys.argv) * 100
    print(sorted(values, key=lambda value: -value), value)


if __name__ == '__main__':
    main()
