"""Walking the lines of a file that was opened to write to

**python rejects this too**, with `io.UnsupportedOperation: not readable` - but not
until the line runs. fastidious says so before the program is built:

    this file was opened to write to, so there are no lines to walk. Open it with the
    mode 'r' to read it

The mode is part of the type here: `open(name, 'w')` is a `std::ofstream` and
`open(name, 'r')` a `std::ifstream`, so the two directions cannot be confused. Without
the rule the c++ compiler would have complained about `std::getline(std::ofstream&,
std::string&)`, which is a sentence about a language the author never wrote.

The right way round is tests/regression/files/writing_to_a_file.py.
"""


def main() -> None:
    """Try to read a file opened for writing"""
    with open('/tmp/fastidious_wrong_direction.txt', 'w', encoding='utf-8') as out:
        for line in out:
            print(line)


if __name__ == '__main__':
    main()
