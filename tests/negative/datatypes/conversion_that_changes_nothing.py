"""Verify that '!s' is not written in an f-string placeholder

A placeholder writes what str() gives already, so '!s' says nothing the placeholder
does not do without it.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Print a word"""
    word = "hello"
    print(f"{word!s}")


if __name__ == '__main__':
    main()
