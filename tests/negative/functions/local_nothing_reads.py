"""A local that is assigned and never read

**pylint says W0612 unused-variable**, so this is the floor rather than fastidious being
strict, and the generated c++ would not compile either: an unread local draws
-Wunused-variable from a build that treats warnings as errors.

A name beginning with an underscore is exempt, that being how python says a name is
there to be ignored and how pylint reads it, and such a one is generated
`[[maybe_unused]]`. The message names that way out.

A name read anywhere counts, including as a subscript: `scores[key] = 0` reads `key`,
which is why `tests/regression/data_types/subscript_on_the_left.py` exists.

The expected diagnostic is checked in beside this file.
"""

import sys


def main() -> None:
    """Work out something and then ignore it"""
    success = len(sys.argv) == 99
    print("done")


if __name__ == '__main__':
    main()
