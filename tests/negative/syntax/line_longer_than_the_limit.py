"""A source line longer than fastidious reads

fastidious refuses a physical line over **120 characters**, and says so before anything
is parsed - so the answer does not depend on whether the long line also happens to be a
syntax error.

**pylint agrees**: C0301 line-too-long, and tools/pre-commit.sh passes it the same 120,
so a file fastidious accepts is a file the lint gate accepts. The number lives in two
places on purpose - `.clang-format` carries its own ColumnLimit for the c++ side -
because the two may want to move independently later.

The limit is on the **physical** line, which is what pylint counts: a docstring spanning
five lines is five lines to pylint and a single token to flex, so a rule written in the
lexer would have measured something else.

The first line below is exactly 120 characters and is fine. The second is 123 and is
not, and **every** offending line is reported rather than just the first - the parser
stops at its first syntax error, but a length check has no reason to.

python shortens a long line by wrapping it inside brackets, and fastidious reads that -
see tests/regression/data_types/multi_line_bracketed_expressions.py. Without implicit
line joining the limit would make some legitimate python unwritable: a deeply nested
annotation can run past 190 characters with nowhere to put the break.
"""


def main() -> None:
    """Hold one line at the limit and one over it"""
    greeting = "yyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyy"
    farewell = "yyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyy"
    print(len(greeting) + len(farewell))


if __name__ == '__main__':
    main()
