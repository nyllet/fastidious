"""open() with no file to open

Every other rule about open() asks something of an argument - the mode has to be a
literal, the encoding has to be utf-8, the name cannot be a file descriptor. This one
asks whether the argument is there at all, and it has to be asked first: the rules
below it read a position that does not exist.

**python raises TypeError and mypy refuses it**, so this sits at the floor. The
encoding is written here although the call has no file name, so the refusal is about
the missing name alone - open() without an encoding has a rule and a test of its own.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Open nothing at all"""
    with open(encoding='utf-8') as handle:
        for line in handle:
            print(line)


if __name__ == '__main__':
    main()
