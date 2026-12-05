"""Whole numbers that do not fit a c++ int

python counts without a width at all, where c++ picks a type and keeps it. fastidious
spells a whole number `int`, which holds every literal anyone normally writes, and
reaches for `long long` only where the value will not fit one - so the number in the
generated program is the number in the python, whichever side of the boundary it falls.

`ceiling` is the largest value an int holds and `beyond` is the next one up, so the two
sit either side of that line. `LIMIT` and the instance attribute are well past it, and
adding `LIMIT` to itself stays right because the sum is as wide as what went into it.

Where a declaration spells the type, the value has to fit what it says: `hinted` is how
an author asks for the room, and a number too large for the `int` it is declared as is
refused rather than narrowed. A literal too large for a `long long` is refused as well,
there being nothing wider to reach for.

**The types are the subject and running proves nothing about them** - an `int` and a
`long long` print the same text - so `large_integers.expected-cpp` is what shows which
spelling each one got. What running proves is that the value survived: every number
here would come out negative if it had been truncated to 32 bits.
"""

LIMIT = 36809551617


class Holder:
    """Hold numbers from either side of the boundary"""

    ceiling = 2147483647
    beyond = 2147483648

    def __init__(self) -> None:
        """Remember one of its own"""
        self.count = 36809551617


def main() -> None:
    """Print numbers from both sides of the boundary"""
    hinted = 36809551617  # fastidious_type: long long
    print(LIMIT)
    print(hinted)
    print(36809551617)
    print(LIMIT + LIMIT)
    print(Holder.ceiling)
    print(Holder.beyond)
    holder = Holder()
    print(holder.count)


if __name__ == '__main__':
    main()
