"""len() counts characters in python and bytes here

A python `str` is a sequence of characters; the `std::string` fastidious generates is a
sequence of bytes. For anything outside ASCII the two disagree: `héllo` is five
characters and six bytes, because the accented letter is two bytes in utf-8.

**Printing is unaffected** - the bytes go to the terminal exactly as python's do, and
the word appears as written. It is `len()` that answers a different number, and with it
anything built on a count.

Counting characters would mean walking the string and skipping utf-8 continuation
bytes, which is not what `std::ssize` does and not what a c++ programmer reading the
output would expect. fastidious follows c++ here and says so, rather than generating a
loop nobody asked for.

**This is an extension rather than a deviation** because python prints something else,
so python cannot supply the expected output - it is checked in as `.expected` instead.
An ASCII string is the same length in both languages, which is the last line here.
"""


def main() -> None:
    """Print a non-ascii word, its length, and the length of an ascii one"""
    text = "héllo"
    print(text)
    print(len(text))
    plain = "hello"
    print(len(plain))


if __name__ == '__main__':
    main()
