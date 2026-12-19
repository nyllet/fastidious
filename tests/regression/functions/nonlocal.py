"""A nested function that changes names of the functions around it, through nonlocal

Without 'nonlocal', python makes an assigned name a local of the nested function. With
it, the name is the outer one, which is what the lambda's capture by reference already
means - so the statement itself leaves nothing in the c++, and every function between
the assignment and the name captures it.
"""


def counted(words: list[str]) -> int:
    """How many of the words are long"""
    total = 0

    def count(word: str) -> None:
        nonlocal total
        if len(word) > 3:
            total += 1

    for word in words:
        count(word)
    return total


def widened(low: int, high: int) -> int:
    """The width of a range a nested function widens at both ends"""
    start = low
    end = high

    def widen() -> None:
        nonlocal start, end  # both of them
        start -= 1
        end += 1

    widen()
    return end - start


def deepest(count: int) -> int:
    """The count, raised two functions down"""
    level = count

    def middle() -> None:
        def inner() -> None:
            nonlocal level
            level = level + 100

        inner()

    middle()
    return level


def main() -> None:
    """Count, widen and raise"""
    print(counted(["a", "fastidious", "program", "is"]))
    print(widened(1, 2))
    print(deepest(5))


if __name__ == '__main__':
    main()
