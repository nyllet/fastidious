"""a range bound the author declared unsigned

    a range counts with a signed number, so 'unsigned long' cannot say how far:
    declare it signed instead

A counted loop counts the way python does, with a signed number, so a step is free to
go backwards. The counter widens to a `long long` where a bound needs the room, which
covers every spelling up to and including `unsigned int` - but the two above that hold
values no signed number does, and comparing the counter against one is a sign mismatch
the generated c++ refuses to build.

Narrowing the bound instead would be the silent kind of wrong, so it is refused and the
author is told to declare it signed. **Both linters are content with both loops** - the
numbers are perfectly ordinary python - so this is fastidious's own call, resting on the
fixed-width integers the README documents.

A number wider than any integer fastidious has is a different refusal and belongs to the
lexer; see tests/negative/datatypes/integer_too_large.py.

The expected diagnostics are checked in beside this file.
"""


def main() -> None:
    """Walk two ranges whose bounds no signed counter can hold"""
    limit = 3  # fastidious_type: unsigned long
    for i in range(limit):
        print(i)

    step = 2  # fastidious_type: unsigned long long
    for j in range(0, 10, step):
        print(j)


if __name__ == '__main__':
    main()
