"""Verify that 'not' is not written in front of a comparison with an opposite

`not count < 2` asks what `count >= 2` asks. pylint says C0117 unnecessary-negation
wherever it can tell what the operands are, which here it cannot - they are
parameters - and fastidious always can. Each of the eight comparisons with an
opposite is negated once, so that each is named with the one it should be.

The expected diagnostics are checked in beside this file.
"""


def report(count: int, limit: int, names: list[str]) -> list[bool]:
    """Ask every negated comparison of the count and the limit"""
    return [
        not count < limit,
        not count <= limit,
        not count > limit,
        not count >= limit,
        not count == limit,
        not count != limit,
        not "rex" in names,
        not "rex" not in names,
    ]


def main() -> None:
    """Ask it"""
    print(report(len("ab"), 2, ["rex"]))


if __name__ == '__main__':
    main()
