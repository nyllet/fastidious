"""A tuple written out that reads a name the same line declares

    low, high = 1, low

python works the whole tuple out before it gives any name a value, so `low` holds
nothing yet: **python raises UnboundLocalError** and **pylint rejects it**, with
`E0601: Using variable 'low' before assignment`. fastidious writes the line as one
declaration per name, and the second would read the first, so it refuses the read
as it refuses `count = count + 1`. The diagnostic is checked in beside this file.
"""


def main() -> None:
    """Read a name before its line gives it a value"""
    low, high = 1, low
    print(low, high)


if __name__ == '__main__':
    main()
