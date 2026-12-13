"""Verify that an optional is checked before it is ordered

python raises TypeError for None < 3. std::optional orders an empty one before
every value, so the generated program would answer True instead.

The expected diagnostic is checked in beside this file.
"""


def first_two(numbers: list[int]) -> int | None:
    """The first two, or None"""
    for number in numbers:
        if number == 2:
            return number
    return None


def main() -> None:
    """Order what may be None"""
    found = first_two([1, 3])
    if found < 3:
        print("small")


if __name__ == '__main__':
    main()
