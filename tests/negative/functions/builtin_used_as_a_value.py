"""A python builtin standing anywhere but in front of its arguments

`function_used_as_a_value.py` beside this one covers a function the module declares,
and the rule there is driven by the marker `FunctionDefNode` puts on the symbol.

The four positions are the ones a value can stand in: an element of a list, the right
of an assignment, an argument, and an operand of a comparison. A program that declares
a `len` of its own is a different thing and keeps it, which is what the lookup in the
rule asks.

**The linters nearly all allow this**: a function is an ordinary value in python, so
pylint scores the file 10.00/10 and mypy reports only the comparison. Note pylint's
`W0143 comparison-with-callable` does fire for a function the module declares and does
not for a builtin, which is why the rule next door cannot be said to cover this one.
The argument for refusing is the c++ one.

The expected diagnostics are checked in beside this file.
"""


def main() -> None:
    """Put a builtin in each position a value can stand in"""
    numbers = [0, len, 3]
    alias = print
    print(numbers)
    print(alias)
    print(print)
    if len == print:
        print('the same')


if __name__ == '__main__':
    main()
