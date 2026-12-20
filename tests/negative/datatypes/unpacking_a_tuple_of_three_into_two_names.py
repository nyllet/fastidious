"""A tuple of three unpacked into two names

`for name, score in results:` over tuples of three leaves one part with nowhere to
go. **python rejects it** at runtime, with `ValueError: too many values to unpack
(expected 2)`, and mypy while reading, in the words fastidious borrows: `Too many values
to unpack (2 expected, 3 provided)`. The diagnostic is checked in beside this file.
"""


def main() -> None:
    """Try to unpack three parts into two names"""
    results: list[tuple[str, int, float]] = [("ada", 1, 2.5)]
    for name, score in results:
        print(name, score)


if __name__ == '__main__':
    main()
