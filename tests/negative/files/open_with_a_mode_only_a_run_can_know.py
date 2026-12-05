"""A mode the caller passes, which the declaration cannot wait for

The mode decides the *type* of the generated variable: a stream opened for reading and
one opened for writing are different c++ types, so the declaration has to be written
with the answer already in hand. A parameter has no value until the function is called,
by which time the declaration is long since written.

A mode held in a name is accepted wherever the name is bound once to a literal, which
tests/regression/files/open_with_a_mode_in_a_name.py covers. What is refused here is
not the spelling but the question: this mode is unanswerable while transpiling, and
would be whichever of 'r', 'w' or 'a' the caller happened to pass.

That is what makes this a refusal rather than a gap. A mode fastidious simply has no
stream for yet is a different thing and is waiting in
tests/backlog/files/open_with_a_mode_that_is_not_implemented.py.

**This is fastidious's own call**: python runs it, mypy is clean and pylint scores it
10.00/10. The parameter is read by the call, so this is not the unused-parameter rule
in disguise.

The expected diagnostic is checked in beside this file.
"""


def count_lines(name: str, mode: str) -> int:
    """Open a file with whatever mode the caller asked for"""
    lines = 0
    with open(name, mode, encoding='utf-8') as handle:
        for line in handle:
            if 'a' in line:
                lines = lines + 1
    return lines


def main() -> None:
    """Read a file with a mode that is only known once this runs"""
    print(count_lines('/etc/hostname', 'r'))


if __name__ == '__main__':
    main()
