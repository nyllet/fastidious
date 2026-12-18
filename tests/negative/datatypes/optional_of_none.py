"""Verify that 'None | None' is refused

It is a union of one type with itself, which mypy reduces to None and fastidious has
no use for: a value that is always None holds nothing worth declaring.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Declare a value that can only be None"""
    nothing: None | None = None
    print(nothing)


if __name__ == '__main__':
    main()
