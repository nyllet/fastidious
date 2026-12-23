"""Joining a list of ints and a list of floats

python answers a list holding both kinds, which mypy types as `list[int | float]`, and
c++ has no element type that is either. `fastidious::concat` joins two lists of one
element type, so the two have to agree. Extending a list of ints with floats is refused
by mypy as well.

The expected diagnostics are checked in beside this file.
"""


def main() -> None:
    """Join and extend lists of two element types"""
    counts = [1, 2]
    halves = [0.5]
    print(counts + halves)
    counts += halves
    print(counts)


if __name__ == '__main__':
    main()
