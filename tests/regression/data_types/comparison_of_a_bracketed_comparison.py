"""A comparison whose operand is a comparison in brackets

`(1 in items) == flag` compares two bools, and python means exactly that. Written
without the brackets, `1 in items == flag` is a chain - `1 in items and items == flag` -
which tests/regression/keywords/chained_comparison.py is about.

The brackets are what tell the two apart, so the parser records them, and the c++ keeps
them round the inner comparison: c++ would read it the same way without, but
-Wparentheses asks to see them.
"""


def main() -> None:
    """Compare what membership answers"""
    items = [1, 2]
    flag = True
    if (1 in items) == flag:
        print("1 is in the list")
    if (3 not in items) != flag:
        print("3 is in the list")
    else:
        print("3 is not in the list")


if __name__ == '__main__':
    main()
