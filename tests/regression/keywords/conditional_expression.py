"""Verify that a conditional expression, 'a if condition else b', becomes '?:'

The condition is tested the way an if tests it, so an empty list is false. Both branches
have to answer one type, as '?:' does, and an optional answers what it holds where the
condition has proven it present. Only the branch the condition picks is worked out,
which '?:' promises as well. A conditional expression groups to the right, so a chain
of them reads as an elif would.
"""

def sign(number: int) -> str:
    """A chain of them, grouped to the right"""
    return "negative" if number < 0 else "zero" if number == 0 else "positive"

def describe(name: str | None) -> str:
    """The optional is read only where the condition proves it present"""
    return name if name is not None else "stranger"

def length_or_zero(name: str | None) -> int:
    """The same proof, from the other branch"""
    return 0 if name is None else len(name)

def first_or_default(numbers: list[int]) -> int:
    """The other branch would raise IndexError, and is never reached"""
    return numbers[0] if numbers else -1

def main() -> None:
    """exercise each shape"""
    for number in [-3, 0, 8]:
        print(sign(number))
    print(describe("ada"))
    print(describe(None))
    print(length_or_zero("ada"))
    print(length_or_zero(None))
    print(first_or_default([4, 5]))
    nothing: list[int] = []
    print(first_or_default(nothing))
    count = 3
    noun = "item" if count == 1 else "items"
    print(f"{count} {noun}")
    print(count * 2 if count > 2 else count)
    print(10 + (1 if count else 0))


if __name__ == '__main__':
    main()
