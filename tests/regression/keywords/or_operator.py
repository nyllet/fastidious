"""The or operator, answering one of its operands

**python's `or` is not c++'s `||`.** `||` answers a bool; python's `or` answers *one of
its operands*, the first that is true, or the last:

    "" or "default"        "default"      a str, not True
    "given" or "default"   "given"
    0 or 42                42

So it has two translations depending on where it stands. Where only its truth is asked
- `if a or b:` - it is `||`; see tests/regression/keywords/and_or_as_conditions.py. As
a value it is a conditional expression whose condition is the test an `if` would make:

    return name or "stranger"      return !name.empty() ? name : "stranger";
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
