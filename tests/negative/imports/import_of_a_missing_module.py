"""Verify that importing a module that is not there is refused in python's words

A module that is not from the standard library is read from beside the file importing
it, and `nosuchmodule.py` is not there. python raises ModuleNotFoundError, whose
sentence this borrows.

The expected diagnostic is checked in beside this file.
"""

import nosuchmodule


def main() -> None:
    """Print what the missing module would have held"""
    print(nosuchmodule.VALUE)


if __name__ == '__main__':
    main()
