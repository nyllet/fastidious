"""One name written twice on the left of an unpacking

**python runs it**, the name ending up with the last part, and mypy accepts it.
**pylint rejects it**, with `W0128: Redeclared variable 'value' in assignment
(redeclared-assigned-name)`, whose words fastidious borrows. A structured binding
declares each name once, so c++ has no way to say it either. The diagnostic is checked
in beside this file.
"""


def bounds(values: list[int]) -> tuple[int, int]:
    """The smallest and the largest value"""
    return (min(values), max(values))


def main() -> None:
    """Unpack two parts into one name"""
    value, value = bounds([4, 1, 7])
    print(value)


if __name__ == '__main__':
    main()
