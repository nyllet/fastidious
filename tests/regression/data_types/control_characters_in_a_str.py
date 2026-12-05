"""A control character in a str is written out when the str is inside a container

python prints a str on its own as the characters themselves, and a str **inside** a
container through `repr`, which writes out whatever a reader could not otherwise see:
a backslash doubles, tab, newline and carriage return take their short forms, and the
rest of the control range becomes a hex escape.

That difference is the point of the test. Printing the bell on its own rings it in
both languages and the two outputs agree trivially; printing the same str inside a
list is where python writes `\\x07` and where a generated program that passed the byte
through would ring the terminal instead - leaving two outputs that look identical and
are not.

Only ASCII is decided this way. python asks whether a character is printable, which
above 0x7f is a question about unicode tables, and a `std::string` holds bytes rather
than characters - the gap `len()` already documents - so a byte that is not ASCII is
passed through unchanged.
"""


def main() -> None:
    """Print strings holding characters a terminal would otherwise swallow"""
    bell = 'alpha\a'
    tabbed = 'one\ttwo'
    broken = 'first\nsecond'
    slashed = 'c:\\path'
    print(bell)
    print([bell, tabbed, broken, slashed])
    print({bell: 1, slashed: 2})
    print(len(bell))


if __name__ == '__main__':
    main()
