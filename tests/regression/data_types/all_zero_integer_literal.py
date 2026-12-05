"""a whole number written with nothing but zeros

python refuses a leading zero in a decimal integer - `007` is a SyntaxError telling the
author to write `0o7` for octal - and makes the one exception for a literal that is all
zeros, which is the number nought however many of them there are.

So `00` is an int, and the difference a reader can see is what it prints: an int writes
`0` where a float writes `0.0`. Both spellings are checked, plain and in an f-string
placeholder, those reaching codegen by different roads.

The leading zeros python does refuse are
tests/negative/datatypes/leading_zeros_in_an_integer.py. A float keeps its own reading
of the same characters: `00.5` and `0e3` are below, and neither is a whole number at
all.
"""


def main() -> None:
    """print each spelling of nought, and two floats that merely look like it"""
    once = 0
    twice = 00
    thrice = 000
    print(once)
    print(twice)
    print(thrice)
    print(f"{twice} and {thrice}")

    half = 00.5
    raised = 0e3
    print(half)
    print(raised)


if __name__ == '__main__':
    main()
