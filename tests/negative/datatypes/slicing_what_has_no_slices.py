"""Slicing what has no slices, or by what is not a number

python raises for each, and so does fastidious, in python's or mypy's words: a
dict is looked up by key and a slice is not one, an int has no elements, a bound
or a step has to be a number, and a step written out as zero is never one.
"""


def main() -> None:
    """Slice wrongly"""
    ages = {'rex': 3}
    count = 3
    numbers = [1, 2, 3]
    print(ages[1:])
    print(count[1:])
    print(numbers['a':])
    print(numbers[::'a'])
    print(numbers[::0])


if __name__ == '__main__':
    main()
