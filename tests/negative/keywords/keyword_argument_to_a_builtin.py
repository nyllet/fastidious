"""A keyword argument where the parameter names are not known

c++ has no keyword arguments, so fastidious accepts one only where it names the
parameter already standing in that position - which it can check against the parameters
recorded on the function's own symbol. A builtin has no such symbol, and neither does a
method reached through an expression, so there is nothing to compare the keyword
against and no way to tell whether dropping it would change which parameter the value
reaches.

Refusing it is therefore about what fastidious can know, not about `sep` in particular,
and the message says so rather than naming a list of callees that would go stale.

**This is fastidious's own call**: python runs it, mypy is clean and pylint scores it
10.00/10. The argument is the generated c++, where the value would have to be written
in a position nobody has checked.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Print two things with no separator between them"""
    print(len('abc'), sep='')


if __name__ == '__main__':
    main()
