"""Test the isupper function"""


def main() -> None:
    """chack some strings"""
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
