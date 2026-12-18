"""A check before a loop, undone further down the loop body

The first turn of each loop reads a value the check proved. The second reads whatever
the end of the first turn left, which here is None:

    'found' may be None, so it cannot be used as a 'list': check it first, as in 'if
    found is not None:'

The body is walked once, top to bottom, so a proof from before the loop has to give
way to any assignment anywhere in the body - not only to one above the use, and not
only to one at the body's own level: a loop or a with inside it counts as well.
"""


def maybe(given: bool) -> list[int] | None:
    """Answer a list, or nothing"""
    if given:
        return [1]
    return None


def in_a_while(again: bool) -> None:
    """Count, then lose the list"""
    found = maybe(again)
    if found is None:
        return
    while again:
        print(len(found))
        found = maybe(False)


def in_a_for(numbers: list[int]) -> None:
    """Count on every turn, then lose the list"""
    found = maybe(True)
    if found is None:
        return
    for number in numbers:
        print(len(found) + number)
        found = maybe(False)


def in_an_inner_loop(turns: int) -> None:
    """Count, then lose the list a level further in"""
    found = maybe(True)
    if found is None:
        return
    while turns > 0:
        print(len(found))
        while turns > 1:
            found = maybe(False)
            turns -= 1
        turns -= 1


def in_a_with(numbers: list[int], name: str) -> None:
    """Count, then lose the list inside a with"""
    found = maybe(True)
    if found is None:
        return
    for number in numbers:
        print(len(found) + number)
        with open(name, encoding="utf-8") as handle:
            found = maybe(handle.name == "")


def main() -> None:
    """Turn each loop more than once"""
    in_a_while(True)
    in_a_for([1, 2])
    in_an_inner_loop(2)
    in_a_with([1, 2], "/dev/null")


if __name__ == '__main__':
    main()
