"""Verify that a finally block does not raise

python raises the new exception in place of the one on its way out, if there is
one. fastidious runs a finally block from a destructor, and an exception thrown out
of a destructor calls std::terminate.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Raise from the finally block"""
    try:
        print("one")
    finally:
        raise ValueError("finally")


if __name__ == '__main__':
    main()
