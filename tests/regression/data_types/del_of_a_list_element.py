"""Deleting an element of a list

`del v[i]` removes the element and shifts the rest down, which c++ writes with
`erase()` - but `erase()` at a position past the end is undefined behaviour, where
python raises IndexError, and a negative position counts from the end in python and
means nothing to an iterator. So it becomes `fastidious::erase_at(v, i)` from
usr/include/fastidious/element.hpp, which answers both questions first, and whose
IndexError carries python's own text.

A dict entry is the other thing `del` removes; a bare `del x` is refused, see
tests/negative/keywords/del_of_a_variable.py.
"""


class Queue:
    """A queue whose first entry can be dropped"""

    def __init__(self) -> None:
        """Start with three entries"""
        self.entries = ['a', 'b', 'c']

    def drop_first(self) -> None:
        """Forget the entry at the front"""
        del self.entries[0]


def main() -> None:
    """Delete elements of a list, from either end and from too far"""
    numbers: list[int] = [1, 2, 3, 4, 5]
    where = 1
    del numbers[0]
    del numbers[-1]
    del numbers[where]
    print(numbers)
    try:
        del numbers[2]
    except IndexError as error:
        print(error)
    queue = Queue()
    queue.drop_first()
    print(queue.entries)


if __name__ == '__main__':
    main()
