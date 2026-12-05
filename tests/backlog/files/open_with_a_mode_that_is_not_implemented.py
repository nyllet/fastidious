"""Creating a file with the mode 'x', which refuses to overwrite one already there

NOT SUPPORTED YET. fastidious rejects this with

    the mode has to be 'r', 'w' or 'a' - read, write or append. Binary mode, the '+'
    modes and 'x' are not implemented yet

**Valid python, and mypy --strict and pylint are both content with it.** 'x' is how a
program says it means to create a file rather than to replace whatever is already at
that name, which is the difference between writing a new file and losing an old one.

c++ says it directly: `std::ofstream out(name, std::ios::noreplace)` leaves the stream
closed when the file is already there, which is the answer python gives by raising
FileExistsError. The mode already decides which stream type is generated, so this is
another answer to a question the lowering is asking anyway.

The other two the message names are further apart than they look. `'+'` is a
`std::fstream` opened `in | out`, so it is the same piece of work as this one.
**Binary mode is not**: python hands back `bytes` rather than `str` there, and
fastidious has no type for that at all, so `std::ios::binary` is the small half of a
much larger question.

A mode held in a name is accepted wherever the name is bound once to a literal, which
is tests/regression/files/open_with_a_mode_in_a_name.py; a mode only a run can
supply is refused for good, which is
tests/negative/files/open_with_a_mode_only_a_run_can_know.py.

This file removes what it wrote, so it can be run again. A run that dies before the
end leaves the file behind, and the next one then fails in python as well - which is
the behaviour under test, arriving at the wrong moment.
"""

import os


def main() -> None:
    """Create a file that must not already exist, read it back and remove it"""
    where = '/tmp/fastidious_exclusive.txt'
    with open(where, 'x', encoding='utf-8') as handle:
        handle.write('written once and never again\n')
    with open(where, 'r', encoding='utf-8') as handle:
        for line in handle:
            print(line.strip())
    os.remove(where)


if __name__ == '__main__':
    main()
