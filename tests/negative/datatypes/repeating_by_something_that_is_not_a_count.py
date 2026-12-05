"""A str or a list multiplied by something that is not a whole number

`text * 3` repeats in python, and only a whole number of times means anything: python
raises `TypeError: can't multiply sequence by non-int` for the rest. c++ has no
`operator*` for a string or a vector at all, so without the rule the generated project
answers *invalid operands of types 'const char [5]' and 'double'* - about an operator
the author never asked for.

Both orders are here, because python takes `3 * text` as readily as `text * 3` and a
rule written for one would silently not apply to the other. The list case is the same
question of the other container that repeats.

**mypy refuses all four** as `Unsupported operand types`, so this is the floor.
`tests/regression/data_types/repeating_a_str_and_a_list.py` is the other side, where
the count is a whole number and both languages agree - including on a count of zero or
less, which answers an empty one rather than raising.

The expected diagnostics are checked in beside this file.
"""


def main() -> None:
    """Repeat by a float and by a str, in both orders"""
    text = "ab"
    values = [1, 2]
    ratio = 1.5
    print(text * ratio)
    print(ratio * text)
    print(text * text)
    print(values * ratio)


if __name__ == '__main__':
    main()
