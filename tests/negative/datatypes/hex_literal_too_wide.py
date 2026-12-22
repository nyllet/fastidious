"""A hex literal wider than a c++ long long

python counts without a limit, and c++ has no integer wider than a long long that
every compiler offers, so fastidious refuses rather than quietly changing the value,
exactly as it does for a decimal literal.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Write a number no c++ integer holds"""
    print(0x1FFFFFFFFFFFFFFFF)


if __name__ == '__main__':
    main()
