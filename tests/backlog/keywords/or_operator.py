"""The or operator

NOT SUPPORTED YET. `or` is lexed - the token OR is returned - and no grammar rule
accepts it:

    syntax error, unexpected OR

**python's `or` is not c++'s `||`.** `||` answers a bool; python's `or` answers *one of
its operands*, the first that is truthy:

    "" or "default"        "default"      a str, not True
    "given" or "default"   "given"
    0 or 42                42

So it has two translations depending on where it stands. In a condition -
`if a or b:` - `||` is right, because only the truthiness is used. As a **value** it is
not: `name = given or "default"` has to become something that yields the operand,
which for a `std::optional` is exactly `value_or`, and otherwise wants a conditional
expression.

`and` has the same split and its own entry, tests/backlog/keywords/and.py. Between
them they are also what
tests/backlog/keywords/none.py's `replacing_none_with_a_default_value` waits for.

Deciding which of the two shapes is meant is a job for lowering, which knows whether
the expression is being used as a condition or as a value.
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
