"""A whole number wider than the parameter it is passed to

Narrowing it on the way in makes the program answer something else - 36809551617 goes
in and -1845154047 comes out - with no diagnostic and no compiler error, c++ treating
the narrowing as perfectly legal. A declaration and a return refuse the same thing, and
a call is the third place such a value arrives.

The three shapes are the three ways it reaches the call: written out, through a
constant, and through a local.

**mypy and pylint accept all three**, python having one integer type, so this rests on
the fixed-width integers README documents: a bare `int` means `int`.

The expected diagnostics are checked in beside this file.
"""

LIMIT = 36809551617


def take(value: int) -> int:
    """Answer what it is given"""
    return value


def main() -> None:
    """Pass a number too wide, three ways"""
    print(take(36809551617))
    print(take(LIMIT))
    held = LIMIT
    print(take(held))


if __name__ == '__main__':
    main()
