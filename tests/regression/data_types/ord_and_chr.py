"""ord() and chr() between a character and its code point

A str is UTF-8 bytes in c++, so chr() writes the code point out as UTF-8, the way
python prints the character, and ord() of a str reads it back: both are functions in
usr/include/fastidious/str.hpp. One character taken from a str by its position is a
char, which is a byte as the position is, and ord() of one is that byte - the code
point wherever the str is ASCII, as every str indexed here is.

ord() of a str that is not one character raises where python raises TypeError, which
fastidious has no c++ class for, so it cannot be caught; a literal is refused instead.
A code point written out of range is refused too, so the ValueError chr() raises for
one is shown here with a code point held in a name.
"""


def rotated(word: str, by: int) -> str:
    """Each letter, all of them lower case, moved along the alphabet, round to the start"""
    answer = ""
    for character in word:
        point = ord(character)
        if point >= ord("a"):
            answer += chr(ord("a") + (point - ord("a") + by) % 26)
        else:
            answer += chr(point)
    return answer


def main() -> None:
    """Turn characters into code points and back"""
    word = "Hello"
    accented = "é"
    print(ord(word[0]), ord("A"), ord(accented), ord("€"))
    print(chr(65), chr(233), chr(8364), chr(ord("a") + 3))
    print(rotated("hello, world", 13), rotated(rotated("hello, world", 13), 13))
    try:
        below = -1
        print(chr(below))
    except ValueError as error:
        print(error)


if __name__ == '__main__':
    main()
