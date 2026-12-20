"""A list unpacked into names by an assignment

    first, second = values

**python runs it**, the list happening to hold two numbers, and mypy accepts it, a
list's length being something it does not check. c++ unpacks with a structured
binding, which has to know while compiling how many parts there are, and a list's
length is known only when the program runs. The diagnostic is checked in beside this
file.
"""


def main() -> None:
    """Try to unpack a list of two"""
    values = [1, 2]
    first, second = values
    print(first, second)


if __name__ == '__main__':
    main()
