"""Verify that an except clause catches one class

python catches any of a tuple of classes in one handler. A c++ catch names one type,
so the handler would have to be written once for each.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Catch either of two exceptions"""
    words = ["one"]
    try:
        print(words[2])
    except (ValueError, IndexError) as e:
        print(e)


if __name__ == '__main__':
    main()
