"""Slicing what has no slices, or by what is not a number

python raises for each, mypy --strict refuses each, and so does fastidious, in
python's or mypy's words: a dict is looked up by key and a slice is not one, an
int has no elements, and a bound has to be a number.
"""


def main() -> None:
    """Slice three things wrongly"""
    ages = {'rex': 3}
    count = 3
    numbers = [1, 2, 3]
    print(ages[1:])
    print(count[1:])
    print(numbers['a':])


if __name__ == '__main__':
    main()
