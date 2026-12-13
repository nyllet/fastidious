"""Verify that a finally block does not leave the loop around the try

python leaves the loop, and throws away the exception on its way out if there is
one: pylint says W0150 lost-exception, and python itself warns. fastidious runs a
finally block from a destructor, which cannot leave a loop.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Leave the loop from the finally block"""
    for word in ["one", "two"]:
        try:
            print(word)
        finally:
            break


if __name__ == '__main__':
    main()
