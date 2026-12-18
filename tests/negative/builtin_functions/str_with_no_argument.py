"""Verify that str() is refused with no argument

str() answers an empty str, which "" says as well. fastidious understands the
one-argument form, which writes a value as text, and no other yet.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Build text from nothing"""
    empty = str()
    print(empty)


if __name__ == '__main__':
    main()
