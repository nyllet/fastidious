"""Verify that sorted()'s keyword arguments are refused where c++ cannot say them

The key may be a lambda, a function or len, and a lambda takes the one element it is
called with. reverse has to be written True or False, since c++ picks the comparison
while compiling. Anything else is not an argument sorted() takes, in python's words.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Sort a few numbers in ways fastidious cannot write"""
    numbers = [3, 1, 2]
    flag = True
    print(sorted(numbers, reverse=flag))
    print(sorted(numbers, key=None))
    print(sorted(numbers, key=lambda: 0))
    print(sorted(numbers, key=lambda first, second: first))
    print(sorted(numbers, cmp=1))


if __name__ == '__main__':
    main()
