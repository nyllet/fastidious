"""ord() of what is not one character, and chr() of what is no code point

python raises TypeError or ValueError for each of these, in the words fastidious
borrows. A literal can be counted as it is read, so the length python would find
there is found here too.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Ask for the code point of what is not a character, and the reverse"""
    print(ord(), ord('ab'), ord(''), ord(5), ord('a', 'b'))
    print(chr(), chr(1, 2), chr(1.5), chr('a'), chr(-1), chr(1114112))


if __name__ == '__main__':
    main()
