"""Slices assigned to or deleted wrongly

python raises for most of these, and fastidious refuses each, in python's or mypy's
words where they have some. A slice is given an iterable, of what the list holds; a
str cannot be changed in place; a dict is looked up by key, and a slice is not one;
and a step written out as zero is never one. Two python accepts: a tuple put in
place of a slice, which is not written yet, and a slice deleted from a value with
no name, which changes nothing anything reads afterwards.
"""


def words() -> list[str]:
    """Some words, built where the caller cannot change them"""
    return ['alpha', 'beta']


def main() -> None:
    """Change slices wrongly"""
    numbers = [1, 2, 3]
    text = "abc"
    ages = {'rex': 3}
    numbers[1:2] = 3
    numbers[1:2] = ['a']
    numbers[1:2] = (4, 5)
    text[1:2] = "x"
    del text[1:2]
    del ages[1:2]
    numbers[::0] = []
    del words()[1:]
    print(numbers, text, ages)


if __name__ == '__main__':
    main()
