"""Verify that a bare 'raise' stands inside an except clause

A bare raise throws again what a handler caught, so outside one there is nothing
for it to throw: python raises RuntimeError, pylint says E0704 misplaced-bare-raise,
and c++'s bare 'throw' calls std::terminate.

The expected diagnostic is checked in beside this file.
"""


def fail(text: str) -> int:
    """Raise again, with nothing having been caught"""
    if text != "three":
        raise
    return 3


def main() -> None:
    """Call it"""
    print(fail("three"))


if __name__ == '__main__':
    main()
