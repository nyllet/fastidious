"""An escape python reads as truncated

`\\x` wants two hex digits after it, `\\u` four, `\\U` eight, and `\\N` wants a character
named in braces. **python refuses the file outright** when one of them is short - not a
warning, as an unknown escape draws, but a SyntaxError: *truncated \\uXXXX escape*. So
this sits at the floor.

c++ does not agree about any of them. It reads as many hex digits as it finds, and for
`\\x` an unbounded run of them, so the same literal is different text in the two
languages - or does not compile at all. The diagnostic borrows python's wording and
adds what it wanted, which is the line the author has to write.

All four are reported at once: each string is its own node and the rule lives in one
pass.

A docstring is checked too, and this one is why the backslashes above are doubled. A
docstring is a string literal to python, so a bare `\\u` in prose would make python
refuse this file for the thing it is meant to document rather than for the lines below
- which is how a test passes for the wrong reason.
"""


def main() -> None:
    """Write four escapes that python will not read"""
    print("a\x0i")
    print("b\u12")
    print("c\U1234")
    print("d\Nx")


if __name__ == '__main__':
    main()
