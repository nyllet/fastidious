"""Splitting a str on a separator

`text.split(",")` answers a list of the pieces. c++ has no member for it, so it is
`fastidious::split(text, separator)` in usr/include/fastidious/str.hpp, answering a
`std::vector<std::string>` that can be walked and printed. The pieces between two
separators side by side are empty strs, as python keeps them, and an empty separator is
python's ValueError.

python's no-argument form splits on runs of whitespace and drops the empty pieces; it
is the same function without the separator, in tests/regression/data_types/str_methods.py.
"""


def main() -> None:
    """Split a str and read the pieces back"""
    text = "alpha,beta,gamma"
    pieces = text.split(",")
    print(len(pieces))
    print(pieces[1])


if __name__ == '__main__':
    main()
