"""verify that a list handed on to a function that changes it is changed in turn

`collect` does nothing to the list of its own; it hands it to `add_elem`, which
appends. python's answer is that the caller's list grows all the same, so both
signatures have to say so - a const reference cannot be handed to a plain one, which
makes a function that only passes a list on as much a changer of it as the one that
appends.

Without that the c++ would not compile, so this is what says the question is asked of
the whole chain rather than of one body at a time.
"""


def add_elem(values: list[int], element: int) -> None:
    """add one element to the incoming list"""
    values.append(element)


def collect(values: list[int]) -> None:
    """hand the list on twice"""
    add_elem(values, 4)
    add_elem(values, 5)


def main() -> None:
    """grow a list through a function that does not touch it itself"""
    numbers = [1, 2, 3]
    collect(numbers)
    print(numbers)
    print(len(numbers))


if __name__ == '__main__':
    main()
