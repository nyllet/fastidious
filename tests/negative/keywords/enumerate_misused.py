"""enumerate() where its c++ cannot stand in for it

enumerate() is the list zipped with a count, `std::views::zip(std::views::iota(0), xs)`,
a view of references like zip(). So it is understood only as what a for walks, into
two names, and only of a list: a str is walked as chars in c++. Its start counts with
an int, and python refuses anything else there too.

The expected diagnostics are checked in beside this file.
"""


def main() -> None:
    """Misuse enumerate"""
    names = ["ann", "bob"]
    counted = enumerate(names)
    for pair in counted:
        print(pair)
    for pair in enumerate(names):
        print(pair)
    for index, letter in enumerate("ab"):
        print(index, letter)
    for index, name in enumerate(names, 1.5):
        print(index, name)


if __name__ == '__main__':
    main()
