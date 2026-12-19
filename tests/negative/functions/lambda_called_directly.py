"""Verify that a lambda called where it is written is refused, in pylint's words

pylint asks for the expression inline instead (C3002), which is all such a call does.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Add one to three through a lambda"""
    print((lambda number: number + 1)(3))


if __name__ == '__main__':
    main()
