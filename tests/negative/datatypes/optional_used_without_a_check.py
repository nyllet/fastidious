"""An optional read as the value it may not be holding

Every one of these asks for something `std::optional` has none of: arithmetic, a
negation of a number, an index, and a str's methods. Codegen reaches the value through
`value()`, so none of them generates c++ that will not compile - each throws instead,
on the statement python raises on. That is not good enough to accept: a program that
cannot be shown to have checked is one fastidious refuses, which is what this file
pins.

Two of them are worth singling out. `answer` is checked and then used *after* the
branch the check governs, so the proof has run out by the time it is read, exactly as
it has for mypy. And a call's answer is read where it stands: there is no name for a
check to have been made about, so the message asks for one rather than for a check
that could not be written.

**mypy refuses six of the seven**, as `Unsupported operand types`, `has no attribute
"strip"` and `Invalid index type`, so those are the floor. The seventh is printing
what a call answered, which mypy allows and fastidious does not - the same call it
makes about printing an optional at all. pylint is content with every one of them,
having no type inference to ask.

`tests/regression/keywords/using_a_checked_optional.py` is the other half: the same
positions, reached after a check that does hold.
"""

import sys


def lookup(wanted: int) -> int | None:
    """Answer the number when it is the one we know, and None when it is not"""
    if wanted == 1:
        return wanted
    return None


def padded(wanted: int) -> str | None:
    """Answer a padded word when it is the one we know, and None when it is not"""
    if wanted == 1:
        return "  one  "
    return None


def main() -> None:
    """Read two optionals without having checked either"""
    answer = lookup(len(sys.argv))
    word = padded(len(sys.argv))
    values = [10, 20]
    print(answer + 1)
    print(-answer)
    print(values[answer])
    print(word.strip())
    if answer is not None:
        print('it is there')
    print(answer * 2)
    print(lookup(len(sys.argv)))
    print(lookup(len(sys.argv)) + 1)


if __name__ == '__main__':
    main()
