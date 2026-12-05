"""A '.' followed by something that is not a name

An attribute is named, so python takes a name after the dot and nothing else. Both
lines here are a `SyntaxError` there - the first is what a mistyped comma looks like,
and python guesses at it: *invalid syntax. Perhaps you forgot a comma?*

The grammar here takes any primary expression after the dot, which is what lets a
literal through. The generated c++ then reads `"a"."b"` and does not compile, so this
is accepted python-that-is-not-python producing c++ that fails in a language the author
did not write.

A placeholder in an f-string takes the same road by a rule of its own, and is checked
by the same one: `{value.2:f}` is a dot followed by a number.

Both are reported at once, the rule living in one pass.
"""


def main() -> None:
    """Put a literal where an attribute name belongs"""
    value = 1.5
    print("a". "b")
    print(f"e = {value.2:f} J")


if __name__ == '__main__':
    main()
