"""Verify that a raised exception is built where it is raised

python builds an object of a class that is raised by name, with no message. An
exception carries one message in fastidious, the standard library's exceptions
being built from one.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Raise the class itself"""
    raise ValueError


if __name__ == '__main__':
    main()
