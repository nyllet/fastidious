"""Verify that 'not' is not written in front of a comparison with an opposite

`not count < 2` asks what `count >= 2` asks. pylint says C0117 unnecessary-negation
wherever it can tell what the operands are, which here it cannot - they are
parameters - and fastidious always can.

The expected diagnostic is checked in beside this file.
"""


def report(count: int, limit: int) -> str:
    """Say whether the count has reached the limit"""
    if not count < limit:
        return "reached"
    return "not yet"


def main() -> None:
    """Ask it"""
    print(report(len("ab"), 2))


if __name__ == '__main__':
    main()
