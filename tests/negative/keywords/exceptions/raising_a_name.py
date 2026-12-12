"""Verify that an exception is raised where it is built, not through a name

c++ throws a copy of what it is handed, so 'throw error' would throw a second
object rather than the one the name holds, and one caught as its base would be cut
down to it. Built on the spot there is nothing to copy. python raises the object
itself, and mypy and pylint accept it.

The expected diagnostic is checked in beside this file.
"""


class CustomError(Exception):
    """An exception of the program's own"""


def fail() -> None:
    """Build an exception first, and raise it through its name"""
    error = CustomError("built ahead")
    raise error


def main() -> None:
    """Catch what fail raises"""
    try:
        fail()
    except CustomError as e:
        print(e)


if __name__ == '__main__':
    main()
