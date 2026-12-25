"""Slices whose bounds count from the end, or are known only while running

Their length has to be measured before a bound can be, so these go through
`fastidious::slice`, which counts a negative bound from the end and clamps each to
the ends as python does - `std::views::drop` and `std::views::take` given a
negative count would be undefined behaviour. The container is evaluated once: a
call is not made again to learn its length.

An `int | None` bound is a `std::optional` handed over as it is, an absent one
standing for the end exactly as python's None does, so it needs no check first.
"""
import sys

GREETING = "hello"


def words() -> list[str]:
    """Some words, saying each time they are built"""
    print('built')
    return ['alpha', 'beta', 'gamma', 'delta']


def positive(number: int) -> int | None:
    """The number where it is above zero, and None where it is not"""
    if number > 0:
        return number
    return None


def main() -> None:
    """Slice by bounds the program works out"""
    count = len(sys.argv)
    numbers = [count, count + 1, count + 2, count + 3, count + 4]
    print(numbers[-2:], numbers[:-1], numbers[1:-1])
    print(numbers[-100:2], numbers[-1:-3], numbers[:-100])
    print(numbers[count:], numbers[:count], numbers[count:count + 2])
    print(numbers[-count:], numbers[count - 10:count + 10])
    print(numbers[None:2], numbers[count:None])
    print(GREETING[-3:], "abcdef"[count:-count], GREETING[:-count] + "!")
    print(words()[-2:])
    print(numbers[positive(count):], numbers[:positive(count - 10)])
    print(f"{numbers[-2:]} {GREETING[:-count]!r}")


if __name__ == '__main__':
    main()
