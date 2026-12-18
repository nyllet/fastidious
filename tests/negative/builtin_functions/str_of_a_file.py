"""Verify that str() is refused for an open file

python writes the file object's class, name, mode and encoding. A c++ stream has
nothing to write itself with, so there is no text to give.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Write a file as text"""
    with open("/dev/null", encoding="utf-8") as handle:
        text = str(handle)
        print(text)


if __name__ == '__main__':
    main()
