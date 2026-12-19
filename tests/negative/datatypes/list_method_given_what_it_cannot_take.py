"""List, set and dict methods given what they cannot take

python raises TypeError for most of these, in the words fastidious borrows, and mypy
refuses extending a list of int with an int or a list of str in its own. Two are python
that fastidious has no c++ for yet: index() between a start and an end, and extend()
of a tuple, which is no range in c++.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Call container methods with what each cannot take"""
    numbers = [1, 2]
    words = ['a']
    seen = {1}
    ages = {'ann': 31}
    numbers.clear(1)
    seen.clear(1)
    ages.copy(1)
    numbers.extend()
    numbers.extend(1)
    numbers.extend(words)
    numbers.extend((1, 2))
    numbers.insert(1)
    numbers.insert('x', 1)
    print(numbers.index(), numbers.index(1, 0), numbers.count())
    numbers.reverse(1)
    numbers.remove()
    numbers.copy(1)


if __name__ == '__main__':
    main()
