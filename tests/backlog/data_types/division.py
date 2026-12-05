"""Dividing one number by another

NOT SUPPORTED YET. `/` is not in the lexer's grammar at all - the token SLASH is
declared and no rule accepts it - so this is

    syntax error, unexpected SLASH

**The translation is not `a / b`**, and that is the whole difficulty. python's `/` is
*true division* and always answers a float:

    7 / 2        3.5        c++ int division gives 3
    6 / 3        2.0        a float, even when it divides exactly
    7 // 2       3          floor division, python's separate operator

So `a / b` between two ints has to become something like
`static_cast<double>(a) / b`, and the result is a Float however the operands were
written. `//` is the one that maps to c++'s `/` for ints, and it is a different token
that fastidious does not lex either - and it floors towards negative infinity where
c++ truncates towards zero, so `-7 // 2` is -4 in python and -3 in c++.

Getting this wrong would be silent: `7 / 2` generating `7 / 2` compiles and answers 3.
"""


def halve(value: int) -> float:
    """Divide a number by two"""
    return value / 2


def main() -> None:
    """Divide a few numbers"""
    print(halve(7))
    print(halve(6))


if __name__ == '__main__':
    main()
