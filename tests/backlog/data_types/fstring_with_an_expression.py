"""An f-string placeholder holding more than a name

NOT SUPPORTED YET:

    syntax error, unexpected FSTRING_MIDDLE, expecting NAME

The grammar's `fstring_expression` is deliberately narrow - a name, an attribute of
one, or a call - and that narrowness is what keeps it clear of the LBRACE ambiguity
with a set literal. Everything below is ordinary python and none of it parses:

    f"{a + b}"        arithmetic
    f"{a * 2}"
    f"{values[0]}"    a subscript
    f"{-a}"           a unary minus

**The error names FSTRING_MIDDLE for a reason worth knowing.** Inside a placeholder the
lexer is in its `<FSTRING_EXPR>` state, where a catch-all rule takes anything that is
not part of an expression it understands - it excludes `.`, `,`, `(`, `)`, digits and
the quote and brace characters precisely so that it does not swallow those whole. An
operator is in none of those, so `+ b` is taken as one FSTRING_MIDDLE and handed to a
grammar with nowhere to put it.

That rule therefore only ever fires on a placeholder fastidious cannot parse: it exists
to make the lexer total, and every token it produces is one the parser refuses. This
file is what covers it.

The workaround is to compute into a name first, which is what
tests/regression/keywords/class/private_member.py had to do for `self.__pin * 2`.
"""


def describe(first: int, second: int) -> str:
    """Say what the two numbers add up to"""
    return f"{first} plus {second} is {first + second}"


def main() -> None:
    """Describe a sum"""
    print(describe(2, 3))


if __name__ == '__main__':
    main()
