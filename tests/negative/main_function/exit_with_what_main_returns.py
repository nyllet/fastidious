"""Verify that 'sys.exit(main())' is refused, main answering nothing

It is a common spelling of the handover, and python runs it, leaving with 0 because
main answered None. But an entry point declared '-> None' answers nothing, and mypy
says so: 'does not return a value (it only ever returns None)', in the words borrowed
here. Calling main on its own is the same program.

The expected diagnostic is checked in beside this file.
"""

import sys


def main() -> None:
    """Say hello"""
    print("hello")


if __name__ == '__main__':
    sys.exit(main())
