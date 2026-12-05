"""sys.argv is a list of str, not a single str

The whole of sys.argv is the argument list and one element of it is a str, so the two
have different types. The list is a `std::vector<std::string>`, built from the argc and
argv that main is handed.

**This file checks the shape rather than the contents**, and it has to: python's
argv[0] is the path of the script and the generated program's is the path of the
binary, so anything that printed an argument would differ between the two by design.
Asking how many there are, and walking them, exercises the list without naming what is
in it.

**It can fail, which is what makes it a test.** Give the whole of sys.argv the type its
elements have and `arguments = sys.argv` declares a `char**`, which is valid c++: both
`len(arguments)` and the loop then refuse to compile, and `print(sys.argv)` would print
a pointer address where python prints the arguments.
"""

import sys


def main() -> None:
    """Count the arguments and walk them"""
    arguments = sys.argv
    print(len(arguments))
    for argument in sys.argv:
        if argument == "":
            print("an empty argument was passed")


if __name__ == '__main__':
    main()
