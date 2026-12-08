"""'and' and 'or' written hard against what stands beside them

The same rule tests/negative/syntax/keyword_with_no_space_beside_it.py holds `is` and
`in` to: a keyword is a word, and `(found)and ready` runs two words together. Each line
below leaves the space out on one side.

**python runs this, and pylint is content.** flake8 reports every line, as E225 and E275.

The expected diagnostics are checked in beside this file.
"""

import sys


def main() -> None:
    """Test two bools with each keyword written against a neighbour"""
    found = len(sys.argv) == 1
    ready = len(sys.argv) == 2
    if (found)and ready:
        print("both")
    if found and(ready):
        print("both")
    if (found)or ready:
        print("either")
    if found or(ready):
        print("either")


if __name__ == '__main__':
    main()
