"""A dict comprehension walking a str

c++ walks a std::string as chars, where python hands over strings of one character, so a
str is not walked by a comprehension until that has a translation of its own.
"""
import sys


def main() -> None:
    """Count where each letter is"""
    word = "abc" * len(sys.argv)
    print({letter: word.count(letter) for letter in word})


if __name__ == '__main__':
    main()
