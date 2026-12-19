"""A floor division or a modulo python refuses

A zero written out as the divisor raises ZeroDivisionError in python, for `//` and `%`
alike. Neither divides anything but numbers, and python's TypeError says so - apart
from a str on the left of `%`, which python formats printf-style instead. fastidious
writes that as an f-string only, and asks for one in pylint's words.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Divide by written-out zeros, divide a list, and format a str with %"""
    count = 3
    values = [1]
    pattern = 'a%d'
    print(count // 0, count % 0)
    print(values // 2)
    print(pattern % count)


if __name__ == '__main__':
    main()
