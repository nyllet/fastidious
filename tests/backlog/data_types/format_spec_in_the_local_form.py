"""A number written the way the machine's locale writes one

python's 'n' is 'g' for a float and 'd' for a whole number, with the locale's grouping
and decimal point - so `f"{1234567.0:n}"` answers '1.23457e+06' rather than the
'1234567.0' a bare placeholder gives.

c++ spells it 'L' beside the type letter, and the two agree where it is measured:
`std::format("{:Lg}", 1234567.0)` answers '1.23457e+06' too, a process starting in the
'C' locale and neither language imbuing another unless it is asked to.

What it waits for: `include/format_spec.hpp` reading 'n' and writing 'L' with 'g' or 'd'
according to the value's type - and **a decision before that**, this being the one spec
whose answer the machine rather than the program decides. That is the argument that made
an encoding compulsory on `open()`, and here it points the other way: refusing 'n' for
good is a defensible answer, and this file is the shape it takes if it is not.
"""


def main() -> None:
    """Write a float and a whole number in the local form"""
    ratio = 1234567.0
    count = 123456789
    print(f"{ratio:n}")
    print(f"{count:n}")


if __name__ == '__main__':
    main()
