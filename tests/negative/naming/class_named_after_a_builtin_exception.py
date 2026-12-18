"""Verify that a class does not take the name of a built-in exception

python lets a module declare its own ValueError, after which every 'except
ValueError' in it means the new class rather than the one python raises - one name
for two classes, depending on where it is read.

The expected diagnostic is checked in beside this file.
"""


class ValueError:
    """A value that went wrong"""

    def __init__(self, code: int) -> None:
        """Remember what went wrong"""
        self.code = code


def main() -> None:
    """Report a code"""
    print(ValueError(3).code)


if __name__ == '__main__':
    main()
