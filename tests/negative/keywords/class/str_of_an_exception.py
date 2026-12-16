"""Verify that an exception class has no __str__ of its own

An exception is printed as the message it carries, which is what c++ asks of it
through what(); a __str__ beside that would be a second answer to the same question.

The expected diagnostic is checked in beside this file.
"""


class Oops(Exception):
    """Something went wrong"""

    def __str__(self) -> str:
        """What went wrong"""
        return "oops"


def main() -> None:
    """Raise and print one"""
    try:
        raise Oops("bad")
    except Oops as error:
        print(error)


if __name__ == '__main__':
    main()
