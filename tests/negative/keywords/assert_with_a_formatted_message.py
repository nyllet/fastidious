"""Verify that the message of an assert is a string literal

static_assert takes a literal, and assert() is given one as '&& "message"', so a
message worked out while running has nowhere to go.

The expected diagnostic is checked in beside this file.
"""
LIMIT = 3


def check(value: int) -> None:
    """Assert something about the value"""
    assert value > 0, f"{value} is not positive"
    print(value)



def main() -> None:
    """Check a value"""
    check(LIMIT)


if __name__ == "__main__":
    main()

