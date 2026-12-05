"""Taking an element off a list by a position that names neither end

Waiting on pop() understanding a position between the ends. Both ends work:
tests/regression/data_types/popping_by_position.py has `pop(0)` and `pop(-1)` in each
spelling, and tests/negative/datatypes/pop_given_a_position.py is the refusal this
replaces.

What is left is the bounds question. python raises IndexError where no element is at
that position, and counts from the end for a negative one - which is what
`fastidious::at` already answers for a read. `erase()` at an iterator past the end is
undefined behaviour instead, so the runtime header wants an overload taking the position
and asking that question before it removes anything.

A position held in a variable is the same work: once the header answers for a written-out
one, nothing about it needs the value while transpiling.
"""


def main() -> None:
    """Pop from the middle, written out and held in a name"""
    values = [1, 2, 3, 4, 5]
    where = 1
    print(values.pop(2))
    print(values.pop(where))
    print(values)


if __name__ == '__main__':
    main()
