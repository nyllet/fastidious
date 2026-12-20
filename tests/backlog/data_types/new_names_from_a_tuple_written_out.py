"""New names given the values of a tuple written out

NOT SUPPORTED YET. fastidious rejects this with

    new names given the values of a tuple written out are not supported yet: give each
    name a line of its own

`width, height = 16, 9` declares two names from two values, and what a c++ programmer
writes for that is two declarations, `auto width = 16;` and `auto height = 9;`. A
structured binding would need a tuple built only to be taken apart again. Since the
names are new, nothing on the right can read them, and the two declarations mean the
same as the one python statement.
"""
import sys


def main() -> None:
    """Declare two names on one line"""
    width, height = len(sys.argv) + 15, 9
    print(width * height)


if __name__ == '__main__':
    main()
