"""A main guard holding more than the call to main(), in a module that declares main().

A function named main is where a fastidious program starts, so where one is declared
the guard's block is written nowhere at all - and anything standing in it is silently
lost. python runs it: this prints "setting up" and then "working", where the generated
program would print only "working".

The two spellings of the handover itself are still accepted, 'main()' and
'sys.exit(main())', main answering None so python leaves with 0 exactly as the
generated main returns 0. Only the extra statements are reported: a print, and a
sys.exit() that hands over nothing.

mypy is clean and pylint scores this 10.00/10. The argument is the silent difference,
not a linter's.
"""

import sys


def main() -> None:
    """Do the work."""
    print("working")


if __name__ == "__main__":
    print("setting up")
    main()
    sys.exit()
