"""Module constants whose repetition is folded, and ones whose is not.

A str repeated by a count that is written out is worked out while transpiling,
so one literal is left behind and the constant can be a view of it. It reads the
same written either way round, python repeating whichever side the count is not
on - and its length is asked for, because that is what a view answers and a bare
literal does not.

Past the length a source line is allowed it stays a call to the runtime header,
which runs when the program starts rather than while it compiles. Repetition is
the one construct here where a short line would otherwise ask for an unbounded
amount of c++, where adding two literals can only ever join what was typed.

A list is repeated by a call whatever its count, a vector being no more a
constant expression than a std::string is.

Printing shows none of that - the same characters come out whichever declaration
carries them - which is why the generated c++ is pinned beside this file.
"""

LINE = "-" * 5
REVERSED = 3 * "ab"
WIDE = "=" * 121
ROW = [0] * 3
JOINED = "ab" + "cd"


def main() -> None:
    """Print the constants."""
    print(LINE)
    print(REVERSED)
    print(len(REVERSED))
    print(WIDE)
    print(ROW)
    print(JOINED)


if __name__ == "__main__":
    main()
