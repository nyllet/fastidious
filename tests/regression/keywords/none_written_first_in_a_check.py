"""None may be written first in a check, and asks the same question

`is` asks whether two names denote one object and has no first or second side, so
`None is not found` is what `found is not None` is. python runs both, mypy --strict
accepts both and pylint scores this file 10.00/10, so refusing the one spelling was
fastidious's own doing rather than a rule it was keeping.

The generated c++ is `found.has_value()` either way round. A comparison with None is
a question about the value an optional holds rather than about where it lives, so
there is no address in it for a side to belong to.

**The prints are what test the narrowing**, which is the half the lowering alone
would not show: an optional may only be read as the value it holds once a condition
has proved it holds one, so `print(found)` under this check is what says the proof
was taken from the side the optional is on. Both polarities are here - a `is not`
proves it where the condition holds, and a plain `is` proves it in the else.

Everything is reached through `len(sys.argv)` so that no condition here is one
cppcheck can work out and fold away.
"""

import sys


def lookup(wanted: int) -> int | None:
    """Answer the number when it is the one we know, and None when it is not"""
    if wanted == 1:
        return wanted
    return None


def main() -> None:
    """Ask an optional about None with the None written first"""
    found = lookup(len(sys.argv))
    missing = lookup(len(sys.argv) + 1)
    if None is not found:
        print(found)
    else:
        print('nothing was found')
    if None is missing:
        print('nothing was missing')
    else:
        print(missing)


if __name__ == '__main__':
    main()
