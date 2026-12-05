"""Join two tuples, and repeat one a whole number of times

NOT SUPPORTED YET. fastidious refuses both lines with

    fastidious has no c++ meaning for 'tuple' + 'tuple' yet
    fastidious has no c++ meaning for 'tuple' * 'int' yet

**The two are one job**, which is why they are one file: a tuple keeps a type per
position, so both of these make a WIDER TYPE rather than a longer value, and both want
the same thing - the answer's type worked out while transpiling. `std::tuple_cat` is
what joining spells; repeating by a count written out in full is the same type repeated
that many times.

Repeating by a count only a run can supply can never be done at all, and that is the
decision hiding in here rather than the work: the width would not be known until the
program ran, and a c++ type has to be known before it does. So the refusal stays for
that shape whatever is implemented for the other two, and it wants its own message.

python answers all three and mypy is content with the two below.
"""


def main() -> None:
    """Join and repeat a tuple"""
    pair: tuple[int, int] = (1, 2)
    print(pair + pair)
    print(pair * 2)


if __name__ == '__main__':
    main()
