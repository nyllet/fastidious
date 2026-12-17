"""Verify that str() is not asked of a value that may be None

python writes 'None' for an absent one, and a c++ program writing the word None is
pretending to have something. Check it first, and ask what it holds.

The expected diagnostic is checked in beside this file.
"""


def describe(name: str | None) -> str:
    """The name, as text"""
    return "name: " + str(name)


def main() -> None:
    """Describe a name"""
    print(describe("Ada"))


if __name__ == '__main__':
    main()
