"""Verify that one of python's exceptions is read only as its message

python's ValueError carries its arguments as 'args', which the c++ it becomes has
no counterpart for: std::invalid_argument holds the one message, written out when
the exception is printed. A class of the program's own may carry anything it sets.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Read the arguments a ValueError was built with"""
    try:
        raise ValueError("not a count")
    except ValueError as e:
        print(e.args)


if __name__ == '__main__':
    main()
