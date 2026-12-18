"""Verify that repr() and '!r' are refused for an exception

python writes the class and its arguments, ValueError('bad'). fastidious writes an
exception as its message, which is what str() gives, and has nothing for the other
form yet.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Write a caught exception as python would read it back"""
    try:
        raise ValueError("bad")
    except ValueError as error:
        print(repr(error))
        print(f"{error!r}")


if __name__ == '__main__':
    main()
