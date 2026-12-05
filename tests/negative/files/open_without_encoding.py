"""open() must be told which encoding to use

Without one, python picks an encoding from the environment, so the same program reads
the same file differently on two machines. **pylint says the same thing**:
`W1514: Using open without explicitly specifying an encoding (unspecified-encoding)`,
which takes this file from 10.00 to 6.00.

It is written as a proper `with`, which matters: `open()` outside one is refused in its
own right (see open_without_with.py), so a version without the `with` would fail for
that reason instead and prove nothing about the encoding. A negative test is only worth
having if it fails on the thing it is named after.

The correct form is tests/regression/files/with_open.py.
"""


def main() -> None:
    """Open a file without saying how it is encoded"""
    with open("/etc/passwd") as handle:
        for line in handle:
            print(line)


if __name__ == '__main__':
    main()
