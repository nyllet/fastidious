"""Verify that an f-string the line ends inside of is reported, in python's words

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Print an f-string with no closing quote"""
    print(f"abc)


if __name__ == '__main__':
    main()
