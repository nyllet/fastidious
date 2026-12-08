"""The or operator

NOT SUPPORTED YET as a value. Where only its truth is asked - a condition, the operand
of `not`, or two bools - it is `||` and works; see
tests/regression/keywords/and_or_as_conditions.py. Anywhere else it is refused:

    'or' answers one of its operands rather than True or False, and using that answer
    as a value is not supported yet: only as a condition, or between two bools

**python's `or` is not c++'s `||`.** `||` answers a bool; python's `or` answers *one of
its operands*, the first that is truthy:

    "" or "default"        "default"      a str, not True
    "given" or "default"   "given"
    0 or 42                42

So it has two translations depending on where it stands. In a condition -
`if a or b:` - `||` is right, because only the truthiness is used. As a **value** it is
not: `name = given or "default"` has to become something that yields the operand,
which wants a conditional expression. For a `std::optional` that is `value_or` only
where what it holds can never be false: a `str | None` holding `""` gives python's
default, and `value_or` gives the `""`.

`and` has the same split and its own entry, tests/backlog/keywords/and.py. Between
them they are also what
tests/backlog/keywords/none.py's `replacing_none_with_a_default_value` waits for.

A conditional expression reads its condition and then the operand it answers, so the
left operand is read twice where python reads it once. That is harmless for a name and
not for a call.
"""


def greet(name: str) -> str:
    """Use the name given, or a stand-in when it is empty"""
    return name or "stranger"


def main() -> None:
    """Greet with and without a name"""
    print(greet("Alice"))
    print(greet(""))


if __name__ == '__main__':
    main()
