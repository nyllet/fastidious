"""Verify that repr() and '!r' are refused for an optional, even a checked one

str() of a checked optional is the str it holds. repr() is not as simple: python writes
the quotes around a str and 'None' for nothing, and fastidious does not write either
for an optional yet.

The expected diagnostic is checked in beside this file.
"""


def find(where: str) -> str | None:
    """The text where there is any, or None"""
    if where:
        return where
    return None


def main() -> None:
    """Write what was found as python would read it back"""
    found = find("a")
    if found is not None:
        print(repr(found))
        print(f"{found!r}")


if __name__ == '__main__':
    main()
