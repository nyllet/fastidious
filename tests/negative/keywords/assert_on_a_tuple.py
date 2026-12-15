"""Verify that an assert is not given a tuple

A bracketed 'assert (x, "message")' asserts a tuple of two, which is always true, so
the check never fails: pylint says W0199 assert-on-tuple, and python warns as well.

The expected diagnostic is checked in beside this file.
"""
LIMIT = 3


def check(value: int) -> None:
    """Assert something about the value"""
    assert (value > 0, "positive")
    print(value)



def main() -> None:
    """Check a value"""
    check(LIMIT)


if __name__ == "__main__":
    main()

