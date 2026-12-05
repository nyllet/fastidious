"""A comparison printed on its own prints as 1 or 0, the way c++ prints a bool

python writes the answer of a comparison as True or False and c++ writes it as 1 or 0.
That is the extension bool_prints_the_cpp_way.py documents, and it is why the expected
output is checked in here as well: python cannot produce it.

The spelling is not what this test is for. What it catches is the bracketing: c++ binds
<< tighter than == and !=, so a comparison handed to std::cout without brackets reads
as '(std::cout << left) == right', which asks something about the stream and does not
compile. Printing the answer of a function that compares hides this entirely, the call
bringing its own brackets - so every comparison here is written out in the print itself,
which is the only shape that can fail. 'is' needs the brackets for the same reason and
is printed here too; what its answer says about identity is a separate extension, which
is.py documents.

The values come from the command line because cppcheck runs over the generated c++ and
folds a comparison between two constants into "always true".
"""

import sys


def main() -> None:
    """Print a comparison in each position that streams one"""
    count = len(sys.argv)
    name = sys.argv[0]
    print(count == 1)
    print(count != 1)
    print(name == 'nothing')
    print(count == 1, count != 1)
    print('the count is one:', count == 1)
    same = count
    print(count is same)


if __name__ == '__main__':
    main()
