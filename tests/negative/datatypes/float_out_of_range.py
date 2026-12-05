"""A float literal too large for a double

**python accepts this** and answers `inf`. c++ has an infinity too, so fastidious could
in principle agree - but `1.0e400` in the source says a number, and silently turning it
into infinity is a different program from the one that was written:

    '1.0e400' does not fit a c++ double. python answers inf for it; fastidious refuses
    rather than quietly changing the value

This is the same reasoning that makes fastidious write a float literal out in full
rather than streaming it: six significant digits would turn `1.23456789012` into
`1.23457`, a different constant in the generated program, arrived at quietly.

The message carries a source location and names the literal rather than `std::stod`,
which would describe the lexer's implementation rather than the program being read.
"""


def main() -> None:
    """Write down a number that does not fit"""
    too_big = 1.0e400
    print(too_big)


if __name__ == '__main__':
    main()
