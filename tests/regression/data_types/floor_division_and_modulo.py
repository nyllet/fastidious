"""Floor division and modulo, as python rounds them

python's `//` rounds down and its `%` takes the sign of the divisor. c++'s `/` and `%`
round toward zero instead, so the two agree only while neither operand is negative:
-7 // 2 is -4 to python and -3 to c++, and -7 % 3 is 2 to python and -1 to c++.

Two whole numbers written out are worked out while transpiling. Anything else goes
through `fastidious::floor_divide` and `fastidious::modulo` in
usr/include/fastidious/arithmetic.hpp, since only a run knows an operand's sign. A
float on either side answers a float, worked out from fmod as python does - so
`1 // 0.1` is 9.0, where flooring the quotient would answer 10.0. `//=` and `%=` are
the same calls assigned back. fmod is not constexpr in libc++, so a module constant
worked out with one, as `HALF_TURN` and `WHOLE_TURNS` are, is `inline const`.

A divisor that turns out zero throws what `except ZeroDivisionError` catches, where
c++'s own integer division would be undefined behaviour. One written out is refused,
see tests/negative/datatypes/floor_division_python_refuses.py.
"""

MINUTES_PER_HOUR = 60
HALF_TURN = 565 % 77.5
WHOLE_TURNS = 565 // 77.5


def on_the_clock(minutes: int) -> str:
    """Write minutes as hours and minutes, the way a clock shows them"""
    hours = minutes // MINUTES_PER_HOUR
    rest = minutes % MINUTES_PER_HOUR
    return f"{hours}:{rest:02}"


def main() -> None:
    """Divide whole numbers and floats of either sign"""
    below = -7
    two = 2
    three = 3
    print(below // two, below % three, 7 % -3, -7 // 2, 7 // 2, 7 % 3)
    half_below = -7.5
    tenth = 0.1
    print(half_below // 2, half_below % 2, 7.5 % -2, 1 // tenth, below // 2.0)
    print(True // 2)
    print(HALF_TURN, WHOLE_TURNS)
    print(on_the_clock(125), on_the_clock(59))
    count = 17
    count //= 5
    print(count)
    count %= 2
    print(count)
    for number in [1, 2, 3, 4]:
        if number % 2 == 0:
            print(number, "is even")
    try:
        print(below // (two - 2))
    except ZeroDivisionError as error:
        print(error)


if __name__ == '__main__':
    main()
