"""Arithmetic over whole-number literals, on both sides of what a c++ int holds

python computes with whatever width an answer needs. c++ computes a constant
expression of int literals *in int*, so the two part company the moment any step of
the sum leaves that range - silently, with the generated program printing a number
nobody wrote. fastidious works the value out while transpiling instead, and writes it
into the output as the literal the author could have written themselves, which is
already as wide as it needs to be.

A sum that stays inside an int is left spelled the way it was written, the generated
code reading better for saying what the author said. `INSIDE` is that case.

The question is asked of the whole expression rather than of one pair at a time, and
`CHAINED` is why that matters: `9 * 1797149` fits an int comfortably, so a pairwise
fold would leave it alone and then multiply it by 176 in int. `RETURNED` is the same
point from the other end - it ends inside an int having left the range on the way, so
only looking at the answer would miss it.

**The spelling is the subject here and running cannot show it**: a folded literal and
the arithmetic it came from print the same text when both fit. That is what
`constant_arithmetic_is_worked_out.expected-cpp` is for. What running proves is that
the value survived - every number past the boundary would come out negative or wrong
had it been computed in an int.
"""

INSIDE = 100 * 200
WIDENED = 771295 * 4175
CHAINED = 9 * 1797149 * 176
RETURNED = 2000000000 + 2000000000 - 2000000000
NEGATED = -771295 * 4175


def main() -> None:
    """Print each sum, from either side of the boundary"""
    print(INSIDE)
    print(WIDENED)
    print(CHAINED)
    print(RETURNED)
    print(NEGATED)


if __name__ == '__main__':
    main()
