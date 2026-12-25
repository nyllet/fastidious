"""Whether a str starts with a capital, asked of a slice of its first character

A slice of an empty str is empty rather than an IndexError, which is what makes
`[:1]` the safe way to ask about a first character that may not be there.
"""


def main() -> None:
    """Check some strings"""
    text1 = "Hello"
    text2 = "hello"
    text3 = ""

    if text1[:1].isupper():
        print(f"{text1} starts with an upper case letter")
    if not text2[:1].isupper():
        print(f"{text2} does NOT start with an upper case letter")
    if not text3[:1].isupper():
        print("an empty string does not start with an upper case letter")
    if not ""[:1].isupper():
        print("an empty string still does not start with an upper case letter")


if __name__ == '__main__':
    main()
