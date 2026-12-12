"""Verify that an exception is built from the one str it carries

python builds an Exception from any arguments at all, and str() of it answers the
message when there was exactly one. c++'s std::runtime_error holds one message,
and has no way to be built from nothing or from a number. Both ways of building
one are asked: a class with no __init__ of its own, and 'super().__init__' in one
that has.

The expected diagnostics are checked in beside this file.
"""


class PlainError(Exception):
    """An exception built by Exception's own __init__"""


class CodedError(Exception):
    """An exception that hands its base a number"""

    def __init__(self, code: int) -> None:
        """Keep the code"""
        super().__init__(code)
        self.code = code


def main() -> None:
    """Raise each and catch it"""
    try:
        raise PlainError()
    except PlainError as e:
        print(e)
    try:
        raise CodedError(3)
    except CodedError as e:
        print(e.code)


if __name__ == '__main__':
    main()
