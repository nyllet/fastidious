"""Verify that the keyword arguments of list.sort(), min() and max() are checked

list.sort() takes what sorted() takes. min() and max() take a key but no reverse, in
python's words, and their default= waits for a translation.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Order a few numbers in ways fastidious cannot write"""
    numbers = [3, 1, 2]
    numbers.sort(key=lambda: 0, cmp=1)
    print(min(numbers, reverse=True))
    print(max(numbers, default=0))


if __name__ == '__main__':
    main()
