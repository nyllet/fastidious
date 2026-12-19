"""del of an element that cannot be deleted

python raises TypeError for both of these, in the words fastidious borrows: a str is
immutable, so it has no element to remove, and a list is indexed by a whole number.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Delete from a str, and from a list by a str"""
    numbers = [1, 2, 3]
    word = 'abc'
    del numbers['a']
    del word[0]
    print(numbers, word)


if __name__ == '__main__':
    main()
