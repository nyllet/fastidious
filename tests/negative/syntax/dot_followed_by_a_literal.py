"""A '.' followed by something that is not a name

An attribute is named, so python takes a name after the dot and nothing else. This is
a `SyntaxError` there, and what a mistyped comma looks like, so python guesses at it:
*invalid syntax. Perhaps you forgot a comma?*

The grammar here takes any primary expression after the dot, which is what lets a
literal through. The generated c++ then reads `"a"."b"` and does not compile, so this
is accepted python-that-is-not-python producing c++ that fails in a language the author
did not write.
"""


def main() -> None:
    """Put a literal where an attribute name belongs"""
    print("a". "b")


if __name__ == '__main__':
    main()
