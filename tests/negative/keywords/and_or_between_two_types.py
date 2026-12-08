"""An 'and' or an 'or' whose operands have different types

python answers one of the operands, so the answer's type depends on which: mypy calls
`count or name` an `int | str`. c++ has to give the expression one type, so each of
these is refused:

    this 'or' answers either an 'int' or a 'str', and c++ has to give it one type

`name or None` is a `str | None` the same way. An int beside a float is refused too:
python would print the int as `3` and the float as `3.0`, and a c++ conditional would
make both a double.
"""


def main() -> None:
    """Pair operands of different types"""
    count = 3
    name = "bob"
    print(count or name)
    print(count or 1.5)
    print(name or None)


if __name__ == '__main__':
    main()
