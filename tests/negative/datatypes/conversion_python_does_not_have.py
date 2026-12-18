"""Verify that a placeholder's conversion is one python has

python knows '!s', '!r' and '!a', and refuses any other letter with the words this
diagnostic borrows - with a format spec after it or without one.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Print a word"""
    word = "hello"
    print(f"{word!x}")
    print(f"{word!x:>8}")


if __name__ == '__main__':
    main()
