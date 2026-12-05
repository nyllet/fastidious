    """A module whose first statement is written away from the left margin

    **python refuses the file**: `IndentationError: unexpected indent`, reported at
    line 1 and read no further. A module is not inside anything, so there is nothing
    for its contents to be indented relative to.

    The docstring you are reading is itself the indented statement, which is why this
    file looks the way it does. Everything below it is written normally - the fault is
    the first line alone.

    A blank line has no indentation to speak of, and python ignores a comment's, so
    both are stepped over to find the line that counts. A licence header indented or
    not is accepted, and `tests/deviations/module_with_license_header.py` is that.

    Asked of the file's bytes before anything is parsed, for the reason the line length
    check is: a docstring is one token to the lexer and as many physical lines as it is
    written across.
    """


def main() -> None:
    """Say something from a module that cannot be read"""
    print("hello")


if __name__ == '__main__':
    main()
