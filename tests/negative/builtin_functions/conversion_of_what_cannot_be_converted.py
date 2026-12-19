"""int(), float() and round() of what they cannot convert

python raises TypeError for most of these, in the words fastidious borrows. Two are
python that fastidious has no c++ for yet: reading a str in another base, and rounding
an int to a number of digits. The calls of no argument answer a constant, which is
clearer written out, and `round(x, None)` is `round(x)` spelled the long way.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Convert what cannot be converted"""
    numbers = [1]
    text = '10'
    print(int(), int(numbers), int(text, 2), int(text, 2, 3))
    print(float(), float(numbers), float(text, 2))
    print(round(), round(text), round(1.5, 1.5), round(1.5, None))
    print(round(1234, -2), round(1.5, 1, 2))


if __name__ == '__main__':
    main()
