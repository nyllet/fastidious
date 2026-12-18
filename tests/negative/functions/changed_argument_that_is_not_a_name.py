"""an argument a function changes and never reads is set but not used

    'add_elem' changes 'values' and never reads it, so this argument is set but not used

The list is written out in the call, appended to, and gone by the next statement, so
nothing will ever read what was put in it, whether it is passed by position or by
name. python runs that and keeps nothing. The
wording is what gcc and clang say about a variable in the same position.

The refusal is about the python rather than about c++, which is what makes it
permanent: work nothing can read is a mistake whatever the output language. A function
that reads the parameter after changing it has something to show for the call, and is
tests/backlog/functions/changed_argument_that_is_read.py.
"""


def add_elem(values: list[int], element: int) -> None:
    """add one element to the incoming list"""
    values.append(element)


def main() -> None:
    """append to a list that is gone by the next line"""
    add_elem([1, 2, 3], 4)
    add_elem(values=[1, 2, 3], element=4)


if __name__ == '__main__':
    main()
