"""Taking an element off either end of a list by position

python's pop(i) takes any position. The two that name an **end** are each a line of
c++: `pop(0)` is the front, and `pop(-1)` is the back, which is what a bare `pop()`
already means. A position between them is
tests/regression/data_types/popping_by_an_arbitrary_position.py.

Each end needs its own c++: the front is `fastidious::pop_front(values)` and the back
`fastidious::pop(values)`. A vector has no `pop_front()` member - taking from the front
is linear, so the standard library leaves it to the author - and `erase()` answers the
element after the one it removed rather than the one removed.

Dropping the answer changes nothing about the call. `values.erase(values.begin())` and
`values.pop_back()` would say the rest of it, and are undefined behaviour on an empty
list where python raises IndexError, so both ends ask first whichever spelling is used.

A list written out on the spot can be popped at the front too, wherever the answer is
read: it lives to the end of the statement and the element is moved out of it before
then.

**Printing cannot tell a dropped pop from a read one**, so what fastidious wrote is
checked in beside this file.
"""


def main() -> None:
    """Pop at each end, reading the answer and dropping it"""
    values = [1, 2, 3, 4, 5, 6]
    print(values.pop(0))
    print(values.pop(-1))
    values.pop(0)
    values.pop(-1)
    print(values)
    print([7, 8, 9].pop(0))


if __name__ == '__main__':
    main()
