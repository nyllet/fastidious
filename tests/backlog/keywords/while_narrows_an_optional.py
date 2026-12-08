"""A while condition proves an optional holds a value, as an if does

    while items:
        items.pop()         'items' may be None, so it cannot be used as a 'list'

`if items:` proves `items` holds a value inside its branch, and the same condition
proves the same thing inside a loop body: the body runs only where it held. What this
waits for is the while loop being given the narrowing the if statement has.
"""


def drain(items: list[int] | None) -> None:
    """Print and remove every item, last first"""
    while items:
        print(items.pop())


def main() -> None:
    """Drain a list and nothing"""
    numbers = [1, 2, 3]
    drain(numbers)
    drain(None)


if __name__ == '__main__':
    main()
