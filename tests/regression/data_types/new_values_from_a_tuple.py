"""Names that already hold a value, given new ones from a tuple

python builds the whole tuple on the right before it assigns any of it, which is what
makes `previous, current = current, previous + current` step a fibonacci sequence.
`std::tie(previous, current) = std::tuple<int, int>{current, previous + current};` does
the same in c++: the tuple is built, and only then are the names assigned.

The tuple may be written out, as there, or come from a call. Three names rotate the
same way, strs as much as numbers, and a nested function gives new values to the names
of the function around it once it says `nonlocal`.
"""
import sys


def bounds(values: list[int]) -> tuple[int, int]:
    """The smallest and the largest value"""
    return (min(values), max(values))


def fibonacci(count: int) -> int:
    """The fibonacci number at a place"""
    previous, current = bounds([0, 1])
    for _ in range(count):
        previous, current = current, previous + current
    return previous


def rotate(word: str) -> None:
    """Rotate three strs one place"""
    first = word
    second = word + "b"
    third = word + "c"
    first, second, third = third, first, second
    print(first, second, third)


def widen() -> None:
    """Give two names new values from a nested function"""
    low = 0
    high = 0

    def measure() -> None:
        """Set both bounds at once"""
        nonlocal low, high
        low, high = bounds([5, 2, 9])
    measure()
    print(low, high)


def main() -> None:
    """Step, rotate and widen"""
    print(fibonacci(len(sys.argv) + 9))
    rotate("a" * len(sys.argv))
    widen()


if __name__ == '__main__':
    main()
