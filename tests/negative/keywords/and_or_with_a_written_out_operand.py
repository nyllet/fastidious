"""An 'and' or an 'or' whose left operand is written out

A literal is true or false before the program runs, so `"hello" and "world"` answers
`"world"` every time and `0 or count` answers `count`. The operand it answers is what
belongs there:

    this operand of 'and' is written out, so it decides the answer the same way every
    run: write the operand it answers instead
"""


def main() -> None:
    """Put a literal on the left"""
    count = 3
    print("hello" and "world")
    print(0 or count)


if __name__ == '__main__':
    main()
