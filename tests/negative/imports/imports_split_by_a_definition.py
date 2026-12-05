"""Imports must be together, not scattered through the module

The first import is where it belongs; the second is not. pylint reports the same
`C0413 wrong-import-position` for it, since what the rule really says is that the
import section ends at the first thing that is not an import.

**A comment between two imports is fine**, and so is a module level dunder such as
`__all__` or `__version__` - PEP 8 places those above the imports on purpose, and
tests/regression/main_function/dunder_before_imports.py covers that.
"""

import sys


def between() -> None:
    """Something between the two imports"""
    print("hello")


import random


def main() -> None:
    """Use them"""
    between()
    print(random.choice([1, 2]))
    sys.exit(0)


if __name__ == '__main__':
    main()
