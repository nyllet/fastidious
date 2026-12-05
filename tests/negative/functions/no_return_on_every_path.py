"""A function that promises a value and can be left without producing one

c++ refuses a function that falls off the end of a non-void body, and **mypy says the
same** - `Missing return statement` - so this is the floor rather than fastidious being
strict. python runs it and answers None, which is the quiet way to be wrong.

`sometimes` below returns on one path and walks off the end on the other; `never`
returns on none at all. What counts as returning is deliberately narrow and matches
what both tools accept: a `return` with a value, an if/elif/else where **every** branch
returns and an else exists, and a `while True` with no `break` in it - control cannot
leave that one except by returning. A `for` never counts, because it may run no times.

A bare `return` answers None and so is not a value, which is what
`tests/regression/keywords/bare_return.py` is about.

The expected diagnostics are checked in beside this file.
"""


def never(flag: int) -> int:
    """Promise a number and say nothing"""
    print(flag)


def sometimes(flag: int) -> int:
    """Answer on one path only"""
    if flag == 1:
        return 1
    print(flag)


def main() -> None:
    """Ask both"""
    print(never(1))
    print(sometimes(2))


if __name__ == '__main__':
    main()
