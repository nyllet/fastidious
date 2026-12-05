"""A call that only prints, standing beside another part of one expression

python works an expression out left to right. c++ fixes that order for a stream of `<<`
and for a braced list, and nowhere else - so two calls in one argument list run in
whichever order the compiler chose. Measured:

    python   alpha / be / 502
    g++      be / alpha / 502

The **value** agrees, neither call reading what the other wrote. The order of the output
does not, and that is a silent wrong answer from a program that is accepted, compiles and
runs. mypy --strict is clean and pylint scores it 10.00/10.

A call that *changes* something is already refused there -
tests/negative/functions/changing_call_beside_another_part_of_an_expression.py - and its
message says to work the parts out in statements of their own, in the order they are
written, which is the rewrite this program wants too. What that rule asks is whether the
call changes anything, and a call that merely prints does not.

Closing it wants a third mark beside the two a body already leaves on its symbol: one
saying the body prints, settled across the calls it makes the way a method's
`onlyReads()` is settled across its class. Until then the rule sees what a call changes
and not what it shows.
"""


def announce(label: str) -> int:
    """Say the label and answer its length"""
    print(label)
    return len(label)


def collect(first: int, second: int) -> int:
    """Join two counts into one number"""
    return first * 100 + second


def main() -> None:
    """Print twice while working one value out"""
    print(collect(announce('alpha'), announce('be')))


if __name__ == '__main__':
    main()
