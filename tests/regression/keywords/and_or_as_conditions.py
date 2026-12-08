"""'and' and 'or' where only their truth is asked

python's `or` answers one of its operands, not a bool, so c++'s `||` means the same
only where nothing but the truth of the answer is used: as a condition, under `not`,
or between two bools. Each operand is then asked the question an `if` would ask of it -
a str or a list whether it is empty, an optional whether it holds a value.

The brackets in `(a or b) and c` are the author's and have to survive into the c++,
where `a || b && c` would group the other way. The optionals show that what the left
operand proves about one holds while the right is read, and after an `if` that leaves.
"""


def describe(name: str, count: int, items: list[int]) -> None:
    """Ask about operands that are not bools"""
    if name or count:
        print("a name or a count")
    if name and items:
        print("a name and some items")
    if not (name or items):
        print("neither a name nor any items")
    while count and items:
        print(items.pop())


def say(answer: bool) -> None:
    """Print a bool as a word"""
    if answer:
        print("yes")
    else:
        print("no")


def grouping(first: bool, second: bool, third: bool) -> None:
    """Keep python's precedence and the author's brackets"""
    say(first or second and third)
    say((first or second) and third)
    say(not first or second)


def either_is_given(a: int, b: int) -> bool:
    """Answer a bool built from two comparisons"""
    return a == 1 or b == 2


def total(a: int | None, b: int | None) -> int:
    """Add two optionals once both are known to hold a value"""
    if a is None or b is None:
        return 0
    return a + b


def bigger_than_one(a: int | None) -> bool:
    """Use an optional only where the left operand has proven it present"""
    return a is not None and a + 1 != 2


def main() -> None:
    """Try each shape both ways"""
    nothing: list[int] = []
    describe("", 0, nothing)
    numbers = [1, 2, 3]
    describe("bob", 2, numbers)
    grouping(True, False, False)
    grouping(False, True, True)
    say(either_is_given(0, 2))
    say(either_is_given(0, 0))
    print(total(3, None))
    print(total(3, 4))
    say(bigger_than_one(None))
    say(bigger_than_one(5))


if __name__ == '__main__':
    main()
