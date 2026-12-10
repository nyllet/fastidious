"""The comment above a module constant moves with it

The constant is written ahead of the function that reads it, and the comment above it
goes along. The deviation is the comment: fastidious reads a comment on a line of its
own as a statement, ending in NEWLINE where CPython emits NL.
"""


def show() -> None:
    """Read a constant declared below this function"""
    print(LIMIT)


# the most there may be
LIMIT = 10


def main() -> None:
    """Call the reader"""
    show()


if __name__ == '__main__':
    main()
