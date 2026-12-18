"""Verify that a with statement over a class nothing declares says only that

`Guard` is declared nowhere, so python raises NameError and the one thing to say is
that. The with statement has its own complaint about what it may enter, which is about
something else and is not repeated on top.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Enter a guard nothing declares"""
    with Guard() as guard:
        print(guard)


if __name__ == '__main__':
    main()
