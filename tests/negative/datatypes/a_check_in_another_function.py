"""A check that proves something in one function, and an unchecked use in another

Both functions take an optional called `items`, and only the first checks it. What
that check proves belongs to the first function's `items` alone: the second one's is
another parameter, and may well be None.

    'items' may be None, so it cannot be used as a 'list': check it first, as in 'if
    items is not None:'

The order is the point. The checked function comes first, so a proof that outlived its
function would cover the unchecked one and the program would be accepted.
"""


def checked(items: list[int] | None) -> None:
    """Check before walking"""
    if items is None:
        return
    for item in items:
        print(item)


def unchecked(items: list[int] | None) -> None:
    """Walk without checking"""
    for item in items:
        print(item)


def main() -> None:
    """Call both with a list"""
    numbers = [1]
    checked(numbers)
    unchecked(numbers)


if __name__ == '__main__':
    main()
