"""Verify that what a container's method answers is not assigned where it answers nothing

list.append() changes the list and answers None. mypy says '"append" of "list" does not
return a value (it only ever returns None)', and c++'s push_back answers void, which
no variable can be declared to hold.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Keep what append answers"""
    items = [1]
    kept = items.append(3)
    print(kept, items)


if __name__ == '__main__':
    main()
