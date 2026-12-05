"""Open a file with the mode held in a name rather than written at the call

The mode decides the *type* of the generated variable - a stream opened for reading and
one opened for writing are two different c++ types - so it has to be known while the
file is transpiled. A name bound once to a literal is known: it is generated
`constexpr std::string_view`, so its value is as available here as the literal it was
written as.

Both scopes are covered because they are constant for different reasons. A module level
name is one by virtue of where it is written, fastidious having constants and no
variables there. A local is one only while a single statement binds it, which is the
same question that decides whether it is generated `constexpr` at all.

What this cannot cover is a mode only a run can supply, and
tests/negative/files/open_with_a_mode_only_a_run_can_know.py is that side of it.

The file this reads is one it writes itself, for the reasons
tests/regression/files/with_open.py gives at length. The lines are read through
`'a' in line` rather than printed, because python's `for line in f` keeps the trailing
newline where `std::getline` strips it.
"""

import os

READING = 'r'
WRITING = 'w'


def write_sample(name: str) -> None:
    """Write the lines this test reads back, with the mode in a module constant"""
    with open(name, WRITING, encoding='utf-8') as handle:
        handle.write('alpha\n')
        handle.write('beta\n')
        handle.write('gamma\n')


def count_lines(name: str) -> int:
    """Count the lines holding an 'a', with the mode in a local"""
    mode = 'r'
    lines = 0
    with open(name, mode, encoding='utf-8') as handle:
        for line in handle:
            if 'a' in line:
                lines = lines + 1
    return lines


def first_line(name: str) -> str:
    """Read the first line back, with the mode in a module constant"""
    answer = 'nothing'
    with open(name, READING, encoding='utf-8') as handle:
        for line in handle:
            answer = line.strip()
            break
    return answer


def main() -> None:
    """Write a file with one mode name and read it back with another"""
    where = '/tmp/fastidious_mode_in_a_name.txt'
    write_sample(where)
    print(count_lines(where))
    print(first_line(where))
    os.remove(where)


if __name__ == '__main__':
    main()
