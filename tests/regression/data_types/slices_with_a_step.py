"""Slices with a step

`[::-1]` is `std::views::reverse`. Any other step goes through `fastidious::slice`,
which walks every step-th position itself: python's rules for a negative step are
not drop and take read backwards, since there a left-out start is the last element
and a left-out stop is one before the first.

The loops compare every start, stop and step in a range around the ends with
python, an empty list and str included. A step of zero raises ValueError in
python's words when it is only known while running.
"""
import sys

GREETING = "hello"


def step_of(count: int) -> int | None:
    """The count where it is large, and None, which is a step of one, where it is not"""
    if count > 5:
        return count
    return None


def sweep(numbers: list[int], text: str) -> None:
    """Every start, stop and step in a range around the ends"""
    steps = [-3, -2, -1, 1, 2, 3]
    for start in range(-6, 7):
        for stop in range(-6, 7):
            for step in steps:
                print(start, stop, step, numbers[start:stop:step], text[start:stop:step])
    for step in steps:
        print(step, [0][::step], ""[::step] + "|")


def main() -> None:
    """Slice with a step"""
    count = len(sys.argv)
    numbers = [count, count + 1, count + 2, count + 3, count + 4]
    print(numbers[::-1], GREETING[::-1], "abc"[::-1], numbers[1:3:1])
    print(numbers[::2], numbers[1::2], numbers[4:0:-1], numbers[:2:-1], numbers[::-2])
    print(numbers[::count + 1], numbers[::step_of(count)], numbers[::-count])
    print(f"{GREETING[::-1]!r}")
    sweep(numbers, "abcde")
    try:
        print(numbers[::count - 1])
    except ValueError as error:
        print(error)


if __name__ == '__main__':
    main()
