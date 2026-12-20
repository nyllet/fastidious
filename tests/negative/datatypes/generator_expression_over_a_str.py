"""A generator expression walking a str or a tuple

c++ walks a std::string as chars, where python hands over strings of one character. A
tuple of mixed elements has no c++ walk at all. Each waits for a translation of its own.
"""
import sys


def main() -> None:
    """Walk the wrong things"""
    word = "ab" * len(sys.argv)
    print(max(letter for letter in word))
    print(max(part for part in (len(sys.argv), 2)))


if __name__ == '__main__':
    main()
