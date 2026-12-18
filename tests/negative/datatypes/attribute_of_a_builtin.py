"""An attribute read off a value of a builtin type

A str, list, set, dict or tuple has methods, which are called, and no data attributes
at all - in python as much as in the c++ they become. So `padded.stri` is a mistake
however it is spelled: **python raises AttributeError and pylint says E1101
no-member**, which puts this at the floor. A number is the same apart from the few
attributes python does give it, which tests/negative/datatypes/attribute_of_a_number.py
is about.

A misspelling is the shape a person actually writes, so the message names the type and
the name rather than talking about members in general. Each shape here reads an
attribute off a different type, the last a parameter, whose type the declaration gives.

The expected diagnostics are checked in beside this file.
"""


def doubled(value: int) -> int:
    """Answer twice what it is given, read off the wrong thing"""
    return value.value * 2


def main() -> None:
    """Read an attribute off a value of each builtin type"""
    padded = '  spaced  '
    values = [1, 2, 3]
    seen = {1, 2}
    scores: dict[str, int] = {"zebra": 8}
    pair = (1, 2)
    ratio = 0.5
    flag = True
    print(padded.stri)
    print(values.lenght)
    print(seen.siz)
    print(scores.entries)
    print(pair.first)
    print(ratio.value)
    print(flag.value)
    print(doubled(2))


if __name__ == '__main__':
    main()
