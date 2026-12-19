"""str methods given what they cannot take

python raises TypeError or ValueError for most of these, in the words fastidious
borrows, and mypy refuses joining a list of int in its own. Three are python that
fastidious has no c++ for yet: find() between a start and an end, split() with a most
number of splits, and join() of anything but a list. `split(None)` is the whitespace
form spelled the long way, and refused as strip(None) is.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Call str methods with what each cannot take"""
    text = 'abc'
    numbers = [1, 2]
    letters = {'a'}
    print(text.upper(1), text.find(), text.find(1), text.find('a', 1))
    print(text.replace('a'), text.replace('a', 1), text.replace('a', 'b', 'c'))
    print(text.split(''), text.split(1), text.split(None), text.split(',', 1))
    print(','.join(numbers), ','.join(letters), text.isdigit(1))


if __name__ == '__main__':
    main()
