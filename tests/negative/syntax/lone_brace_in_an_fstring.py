"""A closing brace in an f-string with no placeholder to close

**python refuses the file**: `SyntaxError: f-string: single '}' is not allowed`. A `{`
opens a placeholder, so the only way to put either brace in the text is to double it -
and that is what makes a single closing one an error rather than a choice.

The doubled form works and is tests/regression/data_types/braces_in_an_fstring.py. The
diagnostic names it, so the advice is one the author can take.

An opening brace needs no rule of its own: a single `{` starts a placeholder, and what
follows is weighed as an expression.
"""


def main() -> None:
    """Write a brace the text cannot hold"""
    count = 2
    print(f"a lone brace: } after {count}")


if __name__ == '__main__':
    main()
