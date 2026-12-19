"""A conditional expression whose branches have different types

python answers one of the branches, so the answer's type depends on which: mypy calls
`count if flag else name` an `int | str`. c++ gives '?:' one type, so each of these is
refused:

    this conditional expression answers either an 'int' or a 'str', and c++ has to give it one type

`name if flag else None` is a `str | None` the same way. An int beside a float is
refused too: python would print the int as `3` and the float as `3.0`, and '?:' would
make both a double.
"""


def main() -> None:
    """Pair branches of different types"""
    count = 3
    name = "bob"
    flag = count > 2
    print(count if flag else name)
    print(count if flag else 1.5)
    print(name if flag else None)


if __name__ == '__main__':
    main()
