"""int(), float() and round() of a number or a str

A number becomes the other kind by c++'s `static_cast`, which truncates a float toward
zero as python's int() does. A number that is already the kind asked for is passed
through as it stands. round() of a float is `std::nearbyint`, which rounds a tie to
the even number as python does, where `std::round` would round it away from zero.

A str is read by the runtime header: `std::stoi` would stop at the first character it
cannot read and take "4.5" for 4, and `std::strtod` reads hexadecimal, where python
raises ValueError for both. round() to a number of digits writes the decimal digits
out and reads them back, which rounds the value as it is stored: 2.675 is a little
less than it looks, so it rounds down, as it does in python.

An int is the c++ `int`, so a str too long for one raises where python would answer a
bigger int, and a float too large for one is undefined behaviour.
"""


def main() -> None:
    """Convert between numbers and strs, and round"""
    text = " 42 "
    price = 3.75
    count = 7
    flag = True
    code = "x9"
    print(int(text) + 1, int(price), int(-price), int(count), int(flag), int(code[1]), int("-1_000"))
    print(float(text), float(count), float(price), float(flag), float("1e3"), float("-inf"))
    print(round(price), round(2.5), round(-2.5), round(3.5), round(count), round(flag))
    print(round(price, 1), round(0.125, 2), round(2.675, 2), round(1250.0, -2))
    for written in ["12", " 1_000 ", "4.5", "0x10", ""]:
        try:
            print(int(written))
        except ValueError as error:
            print(error)
        try:
            print(float(written))
        except ValueError as error:
            print(error)


if __name__ == '__main__':
    main()
