"""A checked name given another value, then used as if still checked

What a check proves is about the value the name held when it was checked. Once the
name is given another value, nothing has checked that one:

    'items' may be None, so it cannot be used as a 'list': check it first, as in 'if
    items is not None:'

Each of the three gives the name its new value a different way. In a branch and in a
loop body, a parameter is declared again - the new value is a new variable. A local
declared outside the branch is the same variable given a new value, and the branch
ends the proof from before it as well, because whether the branch ran is not known
after it.

mypy refuses all three, as python would raise TypeError on the None.
"""


def maybe(given: bool) -> list[int] | None:
    """Answer a list, or nothing, which is what an optional may do"""
    if given:
        return [1]
    return None


def in_a_branch(items: list[int] | None) -> None:
    """Check, then replace and count"""
    if items:
        items = maybe(False)
        print(len(items))


def in_a_loop(items: list[int] | None) -> None:
    """Check on every turn, then replace and count"""
    while items:
        items = maybe(False)
        print(len(items))


def after_a_branch(given: bool) -> None:
    """Check, replace in a branch that may not run, and count after it"""
    found = maybe(given)
    if found is None:
        return
    if given:
        found = maybe(False)
    print(len(found))


def main() -> None:
    """Call all three with a list"""
    numbers = [1]
    in_a_branch(numbers)
    in_a_loop(numbers)
    after_a_branch(True)


if __name__ == '__main__':
    main()
