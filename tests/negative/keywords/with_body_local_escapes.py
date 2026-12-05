"""Rejected: a name declared inside a with body, used after the block

**python accepts this**: the `with` block is not a scope there, so `lines` survives it.

fastidious has block scope, and a `with` becomes a plain pair of braces in c++ - the
very braces that close the file - so a name declared inside dies with it:

    'lines' has not been declared

The `with` variable itself dies too, and that one is not a deviation at all: c++ has to
destroy the stream at the end of the block, which is the whole point of translating a
`with` into a scope. See tests/regression/files/with_open.py.
"""


def count_lines(name: str) -> None:
    """Count the lines of a file, then announce the count"""
    with open(name, 'r', encoding='utf-8') as handle:
        lines = 0
        for line in handle:
            if line:
                lines = lines + 1
    print(lines)


def main() -> None:
    """Call it"""
    count_lines('/etc/passwd')


if __name__ == '__main__':
    main()
