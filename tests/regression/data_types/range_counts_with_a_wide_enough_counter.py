"""a counted loop counts in whatever width its bounds need

python counts without a width and c++ has to name one, so the counter is worked out
from the three arguments: an `int` while they all fit one, a `long long` otherwise.
Each loop below is short, and two of them walk numbers an int cannot reach.

The first loop is the one that says the rule has a floor: every bound fits an int, so
the counter is still written `int` and nothing pays for the wider ones.

A bound may be a **name**, which is why the width is read from the type rather than
from the value - `stop` below is declared `long long` and the loop crosses what an int
holds while counting up to it.

**Without the rule none of these is a wrong answer, they are loops that never end.** A
counter too narrow for its bound wraps round to a negative number instead of counting
further, so the condition is true again and the loop runs for ever. The generated c++
is checked in beside this file, which is what fails quickly and says which counter
changed.
"""


def main() -> None:
    """count four ranges, three of them past what an int holds"""
    for small in range(3):
        print(small)

    for stepped in range(2, 10, 77211594172):
        print(stepped)

    for high in range(77211594172, 77211594175):
        print(high)

    stop = 2147483650  # fastidious_type: long long
    for crossing in range(2147483647, stop):
        print(crossing)


if __name__ == '__main__':
    main()
