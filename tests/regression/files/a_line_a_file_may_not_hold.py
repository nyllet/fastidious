"""A line a file may not hold, so the answer is a 'str | None'

Searching a file for a line is the shape where an answer may legitimately be absent:
the line is either there or it is not, and neither is an error. So `value_of` is
`-> str | None` and its caller has to ask `is None` before it may read what came back,
which is what the generated `std::optional` requires as well.

**Both ways are taken here**, and that is the point of writing two files rather than
one. A test that only ever finds its line leaves the absent half of the rule unrun -
and a generated program that unwrapped an empty optional would print nothing wrong
until the day the line went missing.

**The files are written by the test**, which is the lesson with_open.py already
carries: reading something the machine happens to provide asks whether the file is
there at all, whether it can be read, and whether every byte of it decodes as utf-8 -
three questions this test has no business asking. A file under /proc answers the first
of them differently on every system that is not Linux.

Each line is `strip`ped before it is handed back, so the trailing newline that python's
`for line in f` keeps and `std::getline` drops cannot reach the output. That difference
has a test of its own and does not belong in this one.
"""

import os


def write_file(name: str, body: str) -> None:
    """Write the lines this file is to hold"""
    with open(name, 'w', encoding='utf-8') as handle:
        handle.write(body)


def value_of(name: str, key: str) -> str | None:
    """Give the first line starting with key, or nothing when no line does"""
    with open(name, 'r', encoding='utf-8') as handle:
        for line in handle:
            if line.startswith(key):
                return line.strip()
    return None


def report(name: str, key: str) -> str:
    """Say what a file holds for a key, or that it holds nothing for it"""
    found = value_of(name, key)
    if found is None:
        return 'nothing starts with ' + key
    return 'found ' + found


def main() -> None:
    """Ask two files for a line only one of them has"""
    present = '/tmp/fastidious_line_present.txt'
    absent = '/tmp/fastidious_line_absent.txt'
    write_file(present, 'alpha: 1\nwanted: 42\nbeta: 2\n')
    write_file(absent, 'alpha: 1\nbeta: 2\n')
    print(report(present, 'wanted:'))
    print(report(absent, 'wanted:'))
    os.remove(present)
    os.remove(absent)


if __name__ == '__main__':
    main()
