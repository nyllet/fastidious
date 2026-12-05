"""len() of a str literal counts its characters, not the array holding them

A str literal becomes a `const char[N]` in the generated c++, where `std::ssize` answers
N - the terminating zero included. So the count is taken of a `std::string_view` over the
literal, which holds the characters and nothing more. An empty literal is the sharpest
case: the array is one byte long and the string is none.

**The folded case is what decides where the question is asked.** `"a" + "b"` is an
addition in the python and becomes a single literal only once its operands have been
lowered, so a test passing a literal straight to `len()` would pass with the question
asked one step too early.

A name is counted as it stands - there is no array to overcount - and so is a list, whose
elements are what `std::ssize` was already answering.
"""


def main() -> None:
    """Print the length of a literal, of an empty one, of a fold, of a name and of a list"""
    print(len("abc"))
    print(len(""))
    print(len("head-" + "tail"))
    text = "abcde"
    print(len(text))
    print(len([1, 2, 3]))


if __name__ == '__main__':
    main()
