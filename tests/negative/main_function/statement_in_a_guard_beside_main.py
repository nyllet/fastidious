"""A main guard holding more than the call to main(), in a module that declares main().

A function named main is where a fastidious program starts, so where one is declared
the guard's block is written nowhere at all - and anything standing in it is silently
lost. python runs it: this prints "setting up" and then "working", where the generated
program would print only "working".

The handover itself, 'main()', is still accepted. Only the extra statements are
reported: a print, and a sys.exit() that hands over nothing.
tests/negative/main_function/exit_with_what_main_returns.py is the other spelling of
the handover, which is refused for a reason of its own.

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
