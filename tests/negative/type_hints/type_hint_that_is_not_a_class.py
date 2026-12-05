"""A type hint naming something that is not a class

An annotation naming a class fastidious has not seen is already refused - the name is
looked up once the whole module is known, so a class defined further down the file is
still legal. This is the other way the lookup can fail: the name is there, and it is
not a class at all. The message has to say which of the two happened, or the author
goes looking for a typo in a name they spelled correctly.

**mypy refuses it** - *Function "helper" is not valid as a type* - so this sits at the
floor. python accepts it, annotations not being evaluated, and pylint scores it
10.00/10.

The expected diagnostic is checked in beside this file.
"""


def helper() -> int:
    """Answer a number"""
    return 1


def show(value: helper) -> None:
    """Print whatever it is handed"""
    print(value)


def main() -> None:
    """Ask it"""
    show(1)


if __name__ == '__main__':
    main()
