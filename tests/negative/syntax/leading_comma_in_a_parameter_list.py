"""A parameter list may not start with a comma

python rejects this too, with

    SyntaxError: invalid syntax

so this is not one of the places fastidious is deliberately stricter - it is a plain
syntax error. The grammar has to be written carefully to refuse it, though. Spell the
list like this

    optional_parameter_list: %empty | parameter | optional_parameter_list COMMA parameter

and the recursive alternative can start from the empty one, so `def f(, a: int)` parses
and generates `void f(int a)`. The recursion belongs on a required `parameter_list`
instead, leaving the optional wrapper to choose between empty and that.

`argument_list` is built that way round, so a leading comma in a *call* - `print(,1)` -
is refused by the same message this file gets.
"""


def f(, a: int) -> None:
    """Take one parameter, behind a comma that should not be there"""
    print(a)


if __name__ == '__main__':
    f(1)
