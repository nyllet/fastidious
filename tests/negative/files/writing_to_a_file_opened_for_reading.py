"""Writing to a file that was opened to read from

**python rejects this too**, with `io.UnsupportedOperation: not writable` - but not
until the line runs. fastidious says so before the program is built:

    this file was opened to read from, so it cannot be written to. Open it with the
    mode 'w' to replace it or 'a' to add to it

This is the other half of reading_a_file_opened_for_writing.py: the mode decides which
c++ stream the file is, so each direction refuses what it cannot do. Without the rule
the c++ compiler would have said `std::ifstream has no member named write`, which names
neither the mode nor the fix.
"""


def main() -> None:
    """Try to write to a file opened for reading"""
    with open('/etc/passwd', 'r', encoding='utf-8') as handle:
        handle.write('this would be vandalism if it worked')


if __name__ == '__main__':
    main()
