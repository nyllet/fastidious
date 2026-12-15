"""Verify that a variable is declared in the block that uses it

fastidious gives a name the block it is written in, as c++ does, so 'message' could be
declared inside the if, beside its one use. The wording is cppcheck's, whose
variableScope says the same of a c++ variable.

The expected diagnostic is checked in beside this file.
"""

import sys


def main() -> None:
    """The main function"""
    message = "hello"
    if len(sys.argv) < 5:
        print(message)


if __name__ == '__main__':
    main()
