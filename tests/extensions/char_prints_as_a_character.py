"""A `char` asked for by a fastidious_type comment prints as a character

`# fastidious_type: char` means "I want a c++ `char`", and a c++ `char` is what streams
out of `std::cout`: the letter, not the number. python has no char at all - the value
is an ordinary int there and prints as digits:

    value = 65  # fastidious_type: char      python: 65      fastidious: A

So this cannot be a regression test, which is what puts it here. It is not a deviation
either - the token streams match, and so does every other arithmetic type. It is
simply the one place where naming a c++ type changes what the program prints, because
it is the one c++ arithmetic type whose `operator<<` was never about its numeric value.

`signed char` and `unsigned char` behave the same way; `short` through `long long`, and
`float` through `long double`, all print their digits and live in
tests/regression/data_types/integer_widths.py.

Asking for an arithmetic type fastidious does not know is refused instead - see
tests/negative/type_hints/unknown_integer_width.py.
"""

import sys


def main() -> None:
    """Print one of each char type"""
    given = len(sys.argv)  # 1, but not a constant cppcheck can fold away
    plain = given + 64  # fastidious_type: char
    signed_one = given + 65  # fastidious_type: signed char
    unsigned_one = given + 66  # fastidious_type: unsigned char
    print(plain)
    print(signed_one)
    print(unsigned_one)


if __name__ == '__main__':
    main()
