"""Delete a file with os.remove

`os.remove(path)` becomes `fastidious::remove(path)` rather than
`std::filesystem::remove(path)`, because the two do not agree about the cases python
raises on: the standard call answers false for a file that was never there, and
deletes an empty directory without complaint. Both differences are silent, so the
runtime header keeps python's answer instead - it raises for either, exactly as
`set.remove` is left unmapped rather than being quietly turned into `erase`.

Both spellings work and both are written here: `os.remove` through the module, and
`remove` brought in by `from os import remove`. The second is recognised by the
module the **symbol** came from rather than by how it is spelled, so a program that
declares a `remove` of its own keeps it - see
tests/regression/files/own_remove_is_not_os_remove.py for that half.

**What this catches**: the count at the end is what makes the deletion observable. A
`remove` that quietly did nothing would leave the file in place, `add_to` would append
to what was already there, and the answer would be 3 rather than 1 - so this test
fails if the file survives, which printing alone could never show.

`os.remove` answers None, so there is nothing to assign or print - both are refused,
in tests/negative/keywords/.
"""

import os
from os import remove


def write_line(name: str, text: str) -> None:
    """Add a line to a file, creating it when it is not there"""
    with open(name, 'a', encoding='utf-8') as handle:
        handle.write(text)


def line_count(name: str) -> int:
    """Count the lines of a file"""
    lines = 0
    with open(name, 'r', encoding='utf-8') as handle:
        for line in handle:
            if line:
                lines = lines + 1
    return lines


def main() -> None:
    """Build a file up, delete it, and show that it started again from nothing"""
    where = '/tmp/fastidious_removing_a_file.txt'
    write_line(where, 'the first line\n')
    write_line(where, 'the second line\n')
    print(line_count(where))
    os.remove(where)
    write_line(where, 'the only line\n')
    print(line_count(where))
    remove(where)


if __name__ == '__main__':
    main()
