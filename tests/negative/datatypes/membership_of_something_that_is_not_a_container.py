"""'in' only asks about a container

`1 in n` where `n` is an int has nothing for c++ to ask. fastidious answers `in` for a
dict, a set, a list and a str - each of which has a one-expression answer since c++23 -
and refuses the rest rather than generating something that will not compile.

**python rejects this too**, at runtime: `TypeError: argument of type 'int' is not
iterable`. mypy catches it statically. So the difference is only when it is reported.
"""


def main() -> None:
    """Ask whether a number contains another number"""
    total: int = 5
    if 1 in total:
        print("yes")


if __name__ == '__main__':
    main()
