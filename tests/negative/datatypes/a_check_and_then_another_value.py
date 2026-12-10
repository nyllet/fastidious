"""A checked name given another value, then used as if still checked

What a check proves is about the value the name held when it was checked. Once the
name is given another value, nothing has checked that one:

    'found' may be None, so it cannot be used as a 'list': check it first, as in 'if
    found is not None:'

In a branch and in a loop body the new value is used straight away. After a branch the
proof from before it has ended as well, because whether the branch ran is not known
after it.

mypy refuses all three, as python would raise TypeError on the None.
"""


def maybe(given: bool) -> list[int] | None:
    """Answer a list, or nothing, which is what an optional may do"""
    if given:
        return [1]
    return None


def in_a_branch(given: bool) -> None:
    """Check, then replace and count"""
    found = maybe(given)
    if found:
        found = maybe(False)
        print(len(found))


def in_a_loop(given: bool) -> None:
    """Check on every turn, then replace and count"""
    found = maybe(given)
    while found:
        found = maybe(False)
        print(len(found))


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
    in_a_branch(True)
    in_a_loop(True)
    after_a_branch(True)


if __name__ == '__main__':
    main()
