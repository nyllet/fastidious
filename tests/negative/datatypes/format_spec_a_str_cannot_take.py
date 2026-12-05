"""A sign and an alternate form asked of a str, which python refuses outright.

Both are about how a number is written, and python raises ValueError for
either - 'Sign not allowed in string format specifier' and 'Alternate form
(#) not allowed in string format specifier'. So this is the floor rather
than fastidious being strict, and the program it describes cannot run.
"""


def main() -> None:
    """Ask for a sign and for the alternate form."""
    word = "hi"
    print(f"{word:+5}")
    print(f"{word:#5}")


if __name__ == "__main__":
    main()
