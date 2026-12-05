"""A number written as a percentage

`f"{0.125:%}"` answers '12.500000%': python multiplies by a hundred, writes the result
the way 'f' does, and puts a '%' after it. c++ has no '%' type at all.

**The c++ is not the hard part, measured rather than assumed**: `std::format("{:f}%",
value * 100)` answers what python answers, byte for byte.

What it waits for: lowering recognising '%' and rewriting both halves at once - the
value multiplied by a hundred, the spec's type set to 'f', and a literal '%' after the
placeholder. That is a rewrite of the **value**, where `include/format_spec.hpp` rewrites
only the spec today.

A precision travels with it rather than being a second case: `f"{0.125:.1%}"` is
'12.5%', so the precision belongs to the 'f' the rewrite writes.
"""


def main() -> None:
    """Write a fraction as a percentage, with and without a precision"""
    share = 0.125
    print(f"{share:%}")
    print(f"{share:.1%}")


if __name__ == '__main__':
    main()
