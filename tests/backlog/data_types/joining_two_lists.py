"""Join two lists with '+'

NOT SUPPORTED YET. fastidious refuses it with

    fastidious has no c++ meaning for 'list' + 'list' yet

python joins them into a new list and mypy is content, so this is pending work rather
than a refusal on purpose. Before the operand rule landed it was accepted and the
generated project failed to build - `std::vector` has no `operator+` - which is why the
refusal is what it is: a program that cannot be built is worse than one that is turned
away with a sentence naming what it waits for.

What it waits for is a lowering, not a decision. The c++ is a two-line function in a
runtime header beside `fastidious::repeat`, which is the same shape of answer for the
same reason: python's '+' makes a NEW list, so a copy is faithful rather than a
compromise, and there is no c++ operator to borrow.
"""


def joined(left: list[int], right: list[int]) -> list[int]:
    """Join two lists into a new one"""
    return left + right


def main() -> None:
    """Join two lists"""
    print(joined([1, 2], [3]))


if __name__ == '__main__':
    main()
