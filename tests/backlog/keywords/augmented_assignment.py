"""Augmented assignment

NOT SUPPORTED YET. `+=` and `-=` are lexed - PLUSEQUAL and MINEQUAL are returned - and
no grammar rule accepts either:

    syntax error, unexpected PLUSEQUAL

c++ has the same operators with the same meaning for numbers, so this is the rarest
kind of gap here: **a grammar rule and nothing else**. `total += value` becomes
`total += value`.

Two things are worth checking when it lands rather than after:

    a += b        on a list, python EXTENDS it in place - c++ has no operator for
                  that, and `v += w` on two std::vectors does not compile
    a += b        on a str, python concatenates; std::string does too

`*=` and `/=` are not lexed at all, so they fail as "unexpected input" rather than as
an unexpected token. `/=` also carries the true-division question - see
tests/backlog/data_types/division.py.

The workaround is `total = total + value`, which is what
tests/regression/keywords/break.py had to write.

Note that only the **first** of the two operators is ever lexed: parsing stops at the
`+=` below, so the `-=` further down is never reached and MINEQUAL's lexer rule stays
uncovered. Both are the same feature and belong in one file; a second file written to
reach the other rule would be a test with no program behind it.
"""


def total_of(values: list[int]) -> int:
    """Add the values up"""
    total = 0
    for value in values:
        total += value
    return total


def main() -> None:
    """Add some numbers, then take one away"""
    running = total_of([1, 2, 3])
    print(running)
    running -= 1
    print(running)


if __name__ == '__main__':
    main()
