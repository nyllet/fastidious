"""An attribute read off a str, list, set or dict

Those four have methods, which are called, and no data attributes at all - in python as
much as in the c++ they become. So `padded.stri` is a mistake however it is spelled:
**python raises AttributeError and pylint says E1101 no-member**, which puts this at the
floor.

A misspelling is the shape a person actually writes, so the message names the type and
the name rather than talking about members in general. The four shapes here read an
attribute off each of the four containers in turn.

The expected diagnostics are checked in beside this file.
"""


def main() -> None:
    """Read an attribute off each of the four containers"""
    padded = '  spaced  '
    values = [1, 2, 3]
    seen = {1, 2}
    scores: dict[str, int] = {"zebra": 8}
    print(padded.stri)
    print(values.lenght)
    print(seen.siz)
    print(scores.entries)


if __name__ == '__main__':
    main()
