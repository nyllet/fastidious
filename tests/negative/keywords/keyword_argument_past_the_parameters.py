"""A keyword argument standing past the end of the parameter list

A keyword argument is accepted where it names the parameter already in that position,
which is a comparison against the parameters the function declares. This one stands in
a position the function does not have at all, so there is nothing it could be naming -
a different question from naming the wrong one, and it gets its own message, which
counts the arguments rather than quoting a parameter that does not exist.

**mypy and pylint both refuse it** - pylint calls it E1123 unexpected-keyword-arg - and
python raises TypeError when the call runs, so this sits at the floor.

The expected diagnostic is checked in beside this file.
"""


def greet(name: str, loud: bool) -> None:
    """Say hello"""
    print(name)
    print(loud)


def main() -> None:
    """Call it with one argument too many"""
    greet('world', True, extra=1)


if __name__ == '__main__':
    main()
