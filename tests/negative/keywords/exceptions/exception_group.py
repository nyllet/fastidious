"""Verify that a handler does not catch from an exception group

except* takes the exceptions it names out of an ExceptionGroup, which holds several
raised at once. c++ throws one exception at a time.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Catch from a group"""
    try:
        print("one")
    except* ValueError as e:
        print(e)


if __name__ == '__main__':
    main()
