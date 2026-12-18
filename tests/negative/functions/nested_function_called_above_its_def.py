"""Verify that a nested function is not called above its def

The def binds a local of the function around when it runs, so python raises
UnboundLocalError for a call above it, and the lambda it becomes is not declared there
either. mypy says 'Name "twice" is used before definition', which is borrowed here.

The expected diagnostic is checked in beside this file.
"""


def doubled(count: int) -> int:
    """Call twice before it exists"""
    first = twice(count)

    def twice(value: int) -> int:
        return value * 2

    return first


def main() -> None:
    """Double a number"""
    print(doubled(3))


if __name__ == '__main__':
    main()
