"""A subscript of a literal, of what a call answers, and of an attribute's element

python subscripts anything that has elements, and so does c++ once the thing is an
object: a str literal is a char array in c++, which has no at(), so it is read
through `std::string("abc").at(i)`, and one character of it compares with a char,
as a character of a named str does. A list literal, a tuple literal, a dict literal
and the list `split()` answers are objects already, and are read as they are.
`self.rows[1][0]` reads an element of the element of an attribute. What the
generated c++ says is pinned beside this file.
"""
import sys


class Board:
    """A grid of numbers"""

    def __init__(self) -> None:
        """Fill the grid"""
        self.rows = [[1, 2], [3, 4]]

    def corner(self) -> int:
        """The first number of the last row"""
        return self.rows[1][0]


def main() -> None:
    """Index literals and what calls answer"""
    count = len(sys.argv)
    print("abc"[count])
    print("abc"[-1])
    print([10, 20, 30][count])
    print((7, "seven")[1])
    print({"a": 1, "b": 2}["b"])
    print("a b c".split()[count])
    print(Board().corner())
    if "xyz"[count] == "y":
        print("matched")


if __name__ == '__main__':
    main()
