"""pop given something that is not a position

python raises TypeError for each of these, in the words fastidious borrows: a position
has to be a whole number, and there is only one of it.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Pop by a str, a float, and two positions at once"""
    values = [1, 2, 3, 4]
    print(values.pop("1"))
    print(values.pop(1.0))
    print(values.pop(1, 2))


if __name__ == '__main__':
    main()
