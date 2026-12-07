"""Open a file whose name is a constant rather than a literal

A str constant is spelled `constexpr std::string_view`, and a stream is given a path:
a view converts to neither that nor the `std::string` the generated "cannot open"
message is joined from. Both are positions that *store* the characters, so both have
to ask for an owned one - the same question a parameter, a container element and a
dict key each answer, and the one position nobody had written. A name bound to a
constant is the ordinary way to open a file twice.

**Written with literals this file would pass with none of that in place**: `open('...')`
hands over a `const char[]`, which converts on its own in exactly the positions a view
does not. Every open below names a constant instead - the module's for writing and
appending, a local for reading.

The stream is declared with braces, and that is not a matter of taste: a lone
`std::ofstream handle(std::string(name))` declares a function taking a `std::string`
called name rather than opening anything.

**Running the program cannot see any of this** - the file opens the same however the
name was stored - so what fastidious wrote is checked in beside this file.
"""

import os

WHERE = '/tmp/fastidious_named_by_a_constant.txt'


def fill() -> None:
    """Write the first line, with the module's constant naming the file"""
    with open(WHERE, 'w', encoding='utf-8') as handle:
        handle.write('alpha\n')


def add_more() -> None:
    """Add a second line, which opens the same file for appending"""
    with open(WHERE, 'a', encoding='utf-8') as handle:
        handle.write('beta\n')


def count_lines() -> int:
    """Count what is in the file, with a local constant naming it"""
    here = '/tmp/fastidious_named_by_a_constant.txt'
    lines = 0
    with open(here, 'r', encoding='utf-8') as handle:
        for line in handle:
            if line.strip() != '':
                lines = lines + 1
    return lines


def main() -> None:
    """Write a file through one constant and read it back through another"""
    fill()
    add_more()
    print(count_lines())
    os.remove(WHERE)


if __name__ == '__main__':
    main()
