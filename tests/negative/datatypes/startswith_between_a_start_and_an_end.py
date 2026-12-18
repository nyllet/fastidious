"""Verify that startswith() and endswith() are refused with a start or an end

python looks at the slice between them. c++'s starts_with and ends_with have no such
form, so it would have to be built from a substr, which fastidious does not do yet.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Look for a prefix after the first letter, and a suffix before the last"""
    word = "abcd"
    print(word.startswith("b", 1))
    print(word.endswith("c", 0, 3))


if __name__ == '__main__':
    main()
