"""Bitwise operators on whole numbers

`&`, `|`, `^`, `~` and the two shifts are c++'s own operators with python's meaning,
c++20 having settled that a negative number is two's complement and shifts as python
shifts it. Two differences in grouping are left to codegen: python binds the bitwise
operators tighter than a comparison where c++ binds them looser, so `flags & 1 == 0`
is `(flags & 1) == 0` in both only once it is bracketed; and gcc asks for brackets
around `b & c` in `a | b & c`, which reads the same either way.

A shift by a count written out, from 0 up to one less than an int's 32 bits, is c++'s
`<<` as it stands. Any other count is undefined behaviour in c++, so a count only a run
knows goes through `fastidious::shift_left` and `fastidious::shift_right` in
usr/include/fastidious/arithmetic.hpp, which raise python's ValueError for a negative
count and answer what fits in the int for a wide one - python keeps every bit, which a
fixed width cannot.

Two bools stay a bool under `&`, `|` and `^`, as in python.

A negative number is shifted here only by a count held in a name. Shifted by one
written out it is plain c++ and correct, but cppcheck still holds the rule c++20
retired and calls it undefined behaviour wherever it can see the number is negative.
"""

READ = 4
WRITE = 2
RUN = 1


def letter_for(mode: int, bit: int, letter: str) -> str:
    """The letter where the mode has the bit, and a dash where it does not"""
    if mode & bit:
        return letter
    return "-"


def describe(mode: int) -> str:
    """Spell out a permission mode the way ls does"""
    return letter_for(mode, READ, "r") + letter_for(mode, WRITE, "w") + letter_for(mode, RUN, "x")


def combine(flags: int, mask: int, below: int) -> None:
    """Combine and shift numbers of either sign, by counts written out and not"""
    print(flags & mask, flags | mask, flags ^ mask, ~flags, ~below)
    print(flags << 2, flags >> 1)
    if flags & 1 == 0:
        print(flags, "is even")
    print(flags | mask & 3, (flags | mask) & 3)
    shift = 3
    print(1 << shift, below >> shift, flags << shift + 1)
    wide = 40
    print(below >> wide, flags >> wide)
    flags &= 7
    flags |= 16
    flags ^= 1
    flags <<= 2
    flags >>= shift
    print(flags)
    try:
        print(flags << (shift - 4))
    except ValueError as error:
        print(error)


def main() -> None:
    """Combine, test and shift a few masks"""
    mode = READ | WRITE
    print(describe(mode), describe(mode ^ WRITE), describe(mode | RUN))
    combine(12, 10, -20)
    combine(7, 3, -1)


if __name__ == '__main__':
    main()
