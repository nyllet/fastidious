"""Verify that a container annotation names what the container holds

`items: list = [1, 2]` is python, and mypy --strict refuses it with the words borrowed
here. c++ has no list that is not a list of something, so the annotation gives the
declaration nothing to say - the value would have to say it instead, which is what
leaving the annotation out already does.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Declare four containers without their elements"""
    items: list = [1, 2]
    pair: tuple = (1, "a")
    table: dict = {"a": 1}
    seen: set = {1}
    print(items, pair, table, seen)


if __name__ == '__main__':
    main()
