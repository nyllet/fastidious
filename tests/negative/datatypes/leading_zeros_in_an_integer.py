"""a decimal integer written with a zero in front of it

    leading zeros in a decimal integer are not permitted: write '7'

python refuses this too, and for its own reason: `007` once meant octal 7, and the
spelling was taken away so that nobody reads one as the other. python's message offers
the `0o` prefix instead; fastidious has no such literal, so saying that would name a way
out that is not there. It names the same number without the zeros.

A literal that is **all** zeros is the number nought and is accepted, which is python's
reading as well - see tests/regression/data_types/all_zero_integer_literal.py. The two
sit next to each other in the lexer, and the accepting one is the longer match only
because it has no non-zero digit to offer.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Try to write a number with a zero in front of it"""
    count = 007
    print(count)


if __name__ == '__main__':
    main()
