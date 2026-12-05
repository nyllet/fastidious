"""A name written in both branches of an if and read in only one of them.

python has function scope, so there is one 'label' and the print reads what
either branch put in it. fastidious has block scope - which README.md lists
among the differences - so each branch declares a 'label' of its own, and
the one in the branch that does not print it is never read.

mypy and pylint are both content, pylint's unused-variable being function
scoped as python is. The argument is the generated c++, where the second
branch declares a variable nothing touches.
"""

import sys


def main() -> None:
    """Write a name in both branches, read it in one."""
    if len(sys.argv) == 1:
        label = "one"
        print(label)
    else:
        label = "many"


if __name__ == "__main__":
    main()
