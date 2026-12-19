"""The str methods c++ has no member for

Each becomes a function of the same name in usr/include/fastidious/str.hpp, with the
str it is called on as the first argument: `text.upper()` is
`fastidious::upper(text)`. One that answers a str answers a new one, as python's does.

Three of them answer differently from c++'s nearest member. `find()` answers -1 where
nothing is found, where c++'s find answers npos, so it is not handed on as it stands.
`replace()` and `count()` find an empty str before every character and after the last,
as python finds it, where c++'s searching would loop or stop. `split()` with nothing
given splits on runs of whitespace and drops the empty pieces, and `join()` takes a list
of str.

A std::string holds bytes, so upper(), lower() and the is*() questions are answered for
ASCII only, and a position or a count is in bytes, as len() is. Every str here is ASCII.
"""


def initials(name: str) -> str:
    """The first letter of each word, in capitals"""
    letters = ""
    for word in name.split():
        letters += word[0].upper() + " "
    return ".".join(letters.split())


def main() -> None:
    """Ask a few strs the questions python's str methods answer"""
    text = "Hello, World 42"
    print(text.upper(), text.lower())
    print(text.find("World"), text.find("x"), text.index("o"))
    print(text.count("l"), text.count(""))
    print(text.replace("l", "L"), text.replace("l", "L", 2), "ab".replace("", "-"))
    print(text.split(", "), "  spaced   out ".split())
    print("-".join(["x", "y", "z"]), initials("ada king lovelace"))
    for candidate in ["42", "", "abc", "a1", " ", "ABC", "abc1"]:
        if candidate.isdigit():
            print(candidate, "is digits")
        if candidate.isalpha() and candidate.islower():
            print(candidate, "is small letters")
        if candidate.isalnum() and not candidate.isalpha():
            print(candidate, "has a digit among letters")
        if candidate.isspace():
            print("[" + candidate + "] is space")
        if candidate.isupper():
            print(candidate, "is capitals")
    try:
        print(text.index("q"))
    except ValueError as error:
        print(error)


if __name__ == '__main__':
    main()
