"""Verify that abs() is refused what it has no meaning for

abs() takes one number, and python raises for anything else, in the words below. A
bool python answers as the 0 or 1 it already is, which clang calls having no effect.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Ask for the size of a str, a bool and of two numbers at once"""
    word = "x"
    flag = True
    print(abs(word))
    print(abs(flag))
    print(abs(1, 2))


if __name__ == '__main__':
    main()
