"""int() and float() convert to the c++ type a declaration names

python has one int and one float, so int() and float() alone say nothing about which
c++ number is meant, and are cast to an `int` or a `double`. Where a
`# fastidious_type:` names the type the value is stored as, the cast is to that type
instead:

    half = int(given * 5 / 2)  # fastidious_type: unsigned
    unsigned half = static_cast<unsigned>(static_cast<double>(given * 5) / 2);

A name declared that way keeps its type when it is given another value, so a later
`half = int(...)` is cast to an `unsigned` as well. A value that already is a whole
number, or a str read by `fastidious::to_int`, needs no cast of its own: the
declaration converts it.

A float written out is checked against the type while transpiling, since c++ leaves
the conversion undefined where the whole part does not fit. The values in `edges` are
the ones at the ends that still do: tests/negative/builtin_functions holds the ones
past them.

What the program prints cannot show which cast was written, so the generated c++ is
pinned in `conversion_to_a_declared_type.expected-cpp`. The float is printed with a
format spec, since a c++ `float` holding a whole number prints no `.0`.
"""
import sys


def edges() -> None:
    """Constants whose whole part just fits the type they are converted to"""
    above = int(-0.5)  # fastidious_type: unsigned
    highest = int(2147483647.9)
    lowest = int(-2147483648.5)
    widest = int(4294967295.5)  # fastidious_type: unsigned
    print(above, highest, lowest, widest)


def main() -> None:
    """Convert to the type each declaration names"""
    given = len(sys.argv)
    half = int(given * 5 / 2)  # fastidious_type: unsigned
    wide = int(given * 7.5)  # fastidious_type: unsigned long long
    narrow = float(given * 3)  # fastidious_type: float
    counted = int(given > 0)  # fastidious_type: unsigned short
    read = int("42")  # fastidious_type: unsigned
    whole = int(given)  # fastidious_type: long long
    plain = int(given / 2)
    print(half, wide, f"{narrow:.1f}", counted, read, whole, plain)
    half = int(given * 9 / 2)
    print(half)
    edges()


if __name__ == '__main__':
    main()
