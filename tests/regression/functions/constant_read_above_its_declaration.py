"""A module constant read by a function written above it

python resolves a module level name when the function runs rather than where it is
written, so a constant declared below its reader is ordinary python. c++ resolves it
where the function is written, so the module's constants are written first - in the
order they were declared, one being allowed to read another - and the functions after
them.
"""


def show() -> None:
    """Read a constant declared below this function"""
    print(LIMIT)


LIMIT = 10


def main() -> None:
    """Call the reader"""
    show()


if __name__ == '__main__':
    main()
