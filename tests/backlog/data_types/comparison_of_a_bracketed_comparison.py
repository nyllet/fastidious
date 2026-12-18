"""A comparison whose operand is a comparison in brackets

`(1 in items) == flag` compares two bools, and python means exactly that. Written
without the brackets, `1 in items == flag` is a chain - `1 in items and items == flag` -
which fastidious refuses, since c++ has no chains and reads it the other way.

The brackets are what tell the two apart, and the grammar hands back what they held
without them, so today both are refused as a chain. This waits for the parser to record
that an expression was bracketed.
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
