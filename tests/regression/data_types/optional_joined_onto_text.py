"""An optional str, checked, joined onto text

Once `found is not None` has been asked, the optional is used as the str it holds,
which in c++ means reaching into it: a piece of a concatenation is a value, where a
printed optional would be asked whether it holds one.
"""

import sys


def find(wanted: str, where: str) -> str | None:
    """The wanted text where it is found, or None"""
    if wanted in where:
        return wanted
    return None


def main() -> None:
    """Join the found text onto some punctuation"""
    found = find("", sys.argv[0])
    if found is not None:
        line = found + "!"
        print(line)
        print("[" + found + "]")


if __name__ == '__main__':
    main()
