"""A bare return in a function that answers an optional

python answers None for it, and mypy refuses it: Return value expected. The empty
optional is written 'return None'.
"""


def lookup(wanted: int) -> int | None:
    """Answer the number when it is the one we know"""
    if wanted == 1:
        return
    return wanted


def main() -> None:
    """Look one number up"""
    found = lookup(2)
    if found is not None:
        print(found)


if __name__ == '__main__':
    main()
