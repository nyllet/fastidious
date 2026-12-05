"""Deleting an element of a list should work

NOT SUPPORTED YET. fastidious rejects this with

    del is only understood for a dict entry, and 'numbers' is a 'list'

`del v[0]` removes the element and shifts the rest down, which c++ writes as
`v.erase(v.begin() + 0)` - a different shape from the `d.erase(key)` a dict gets, but a
perfectly ordinary one. **This is meant to work**, which is why it is here rather than
in tests/negative: only a dict is implemented so far.

It belongs here rather than in tests/negative, which is for what fastidious must
reject rather than for what it has not got round to. A bare `del x` does belong there,
and is there: see tests/negative/keywords/del_of_a_variable.py.

Two things to settle when implementing it. A negative index (`del v[-1]`) counts from
the end in python and has no direct c++ equivalent, the same question tuples raised.
And the index is an expression rather than a constant, unlike a tuple's, so there is
nothing to check at transpile time - an out of range index is a python IndexError and
would be undefined behaviour in c++, which argues for `v.erase(v.begin() + i)` only
after a bounds check, or for `.at()`-style behaviour.
"""


def main() -> None:
    """Delete an element of a list"""
    numbers: list[int] = [1, 2, 3]
    del numbers[0]
    print(numbers)


if __name__ == '__main__':
    main()
