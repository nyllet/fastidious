"""Arithmetic over whole-number literals answers what python answers

python computes with whatever width the answer needs. c++ computes a constant
expression of two `int` literals **in int**, so `771295 * 4175` is
*integer overflow in expression of type 'int'* there while python answers
3220156625 - and the generated project does not build at all.

The value is known while transpiling, so one that does not fit an int is written as
itself: the same literal the author could have written instead, which is already
widened correctly. `big` below proves that, and `product` proves the inconsistency it
closes - the two lines hold the same number, one written out and one computed, and
without the folding only the computed one would overflow.

**A sum that fits is deliberately left as it was written.** `small` generates
`100 * 200`, not `20000`, because the generated code reads better for saying what the
author said and there is nothing to fix. That is the whole of the rule: fold where c++
would otherwise answer something python does not.
"""


def main() -> None:
    """Compute numbers on both sides of what an int can hold"""
    big = 3220156625
    product = 771295 * 4175
    stepped = 2147483647 + 1
    small = 100 * 200
    print(big)
    print(product)
    print(stepped)
    print(small)


if __name__ == '__main__':
    main()
