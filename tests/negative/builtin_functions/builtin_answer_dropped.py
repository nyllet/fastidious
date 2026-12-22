"""A builtin called on a line of its own, which drops what it answers

python works the value out and throws it away, and pylint says nothing about a call.
Every builtin fastidious knows but print() and open() only answers a value, so the
line does nothing, and c++ agrees: an int() of an int is the int itself, which g++
refuses as a statement with no effect, and a str() is a [[nodiscard]] call.

The expected diagnostics are checked in beside this file.
"""
import sys


def main() -> None:
    """Drop what each builtin answers"""
    values = [1, len(sys.argv)]
    count = len(values)
    int(count)
    float(count)
    str(count)
    abs(count)
    len(values)
    sorted(values)
    print(count)


if __name__ == '__main__':
    main()
