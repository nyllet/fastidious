"""Verify that a finally block does not go on to the next turn of the loop

python starts the next turn, and throws away the exception on its way out if there
is one, which python itself warns about. fastidious runs a finally block from a
destructor, which cannot reach the loop around it.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Start the next turn from the finally block"""
    for word in ["one", "two"]:
        try:
            print(word)
        finally:
            continue


if __name__ == '__main__':
    main()
