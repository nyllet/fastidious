"""Verify that a finally block does not return

python returns from the function, and throws away the exception on its way out if
there is one: pylint says W0150 lost-exception, and python itself warns. fastidious
runs a finally block from a destructor, which cannot return from the function.

The expected diagnostic is checked in beside this file.
"""


def shown(text: str) -> None:
    """Return whatever happens"""
    try:
        print(text)
    finally:
        return


def main() -> None:
    """Call it"""
    shown("three")


if __name__ == '__main__':
    main()
