"""A source file that is not utf-8

python refuses to read this file - `SyntaxError: Non-UTF-8 code starting with '\xe9' ...
but no encoding declared` - so refusing it is the floor. fastidious reads source as
utf-8, as python 3 does, and says so before anything is parsed.

The byte below is `e9`, which is a latin-1 `e` with an acute accent and cannot start a
utf-8 sequence. A file saved as utf-8 spells the same character as two bytes and is
accepted - valid utf-8 in a string or a docstring is not what this is about.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Print a word that was saved in the wrong encoding"""
    print("héllo")


if __name__ == '__main__':
    main()
