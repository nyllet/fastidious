"""An import must be at the top of the module

PEP 8 puts imports after the module docstring and before everything else, and
**pylint enforces it**: `C0413: Import "import sys" should be placed at the top of the
module (wrong-import-position)`, which takes this file from 10.00 to 8.57.

python itself accepts it, and so does mypy - an import is an ordinary statement that
happens to run where it is written.
"""


def first() -> None:
    """Something defined before the import"""
    print("hello")


import sys


def main() -> None:
    """Use the late import"""
    first()
    sys.exit(0)


if __name__ == '__main__':
    main()
