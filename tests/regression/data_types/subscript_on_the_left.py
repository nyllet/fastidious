"""A name used only as a subscript on the left of an assignment

`scores[key] = 0` **reads** `key` and writes an element of `scores`, so the subscript is
walked like any other expression. Without that an undeclared name there goes unreported
and reaches the c++ compiler, and a name used only this way looks like one nothing reads.

The loop below is the shape that makes it matter: `key` is never mentioned anywhere else.
"""


def main() -> None:
    """Zero every value, reaching each one through its key"""
    scores: dict[str, int] = {"alpha": 1, "beta": 2}
    for key in scores:
        scores[key] = 0
    print(scores)


if __name__ == '__main__':
    main()
