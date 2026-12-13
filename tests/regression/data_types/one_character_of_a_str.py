"""One character read out of a str, used everywhere a str can be

python has no character type: 'word[0]' is a str of one character. c++ reads it as a
char, which compares with a string literal by the literal's address, and from which no
std::string is built implicitly. So the char stays a char where c++ means the same
by it - printed, compared with another char, compared with a literal of one character
written as a char literal, looked for in a str - and is made 'std::string(1, c)'
everywhere a str is stored, passed, returned, counted, looked in or compared with one.

The spelling of each use is the subject, so the generated c++ is pinned beside this
file.
"""
import sys


def shout(text: str) -> str:
    """Add an exclamation mark"""
    return text + "!"


def first_of(text: str) -> str:
    """Answer the first character"""
    return text[0]


def main() -> None:
    """Use one character every way there is"""
    word = "abc" * len(sys.argv)
    print(word[0])
    if word[0] == "a":
        print("starts with a")
    if word[-1] != "x":
        print("does not end with x")
    if word[0] < "b":
        print("before b")
    other = "b" * len(sys.argv)
    if word[1] == other:
        print("b in the middle")
    if word[0] != word[1]:
        print("the first two differ")
    first = word[0]
    first = first + "?"
    print(first)
    print(shout(word[0]))
    print(first_of(word))
    print(word[0] + word[1])
    joined = word[0] + "!"
    print(joined)
    letters = ["x"]
    letters.append(word[2])
    print(letters)
    if word[0] in ["a", "e"]:
        print("a vowel")
    if word[1] in "xyz":
        print("not reached")
    else:
        print("not in xyz")
    if "b" in word[1]:
        print("b is the second")
    print(len(word[0]))


if __name__ == '__main__':
    main()
