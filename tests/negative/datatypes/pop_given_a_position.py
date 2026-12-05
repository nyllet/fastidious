"""Popping by a position that names neither end

python's pop(i) takes any position. fastidious understands the two that name an **end** -
`pop(0)` and `pop(-1)` - because each is a line of c++: `erase(begin())` and
`pop_back()`, with a runtime helper where the answer is read. Both are in
tests/regression/data_types/popping_by_position.py.

A position between them is a different piece of work rather than a different spelling:
it wants the bounds question `fastidious::at` already answers, since python raises
IndexError where no element is there and `erase()` at an iterator past the end is
undefined behaviour. tests/backlog/data_types/popping_by_an_arbitrary_position.py is the
program this refusal is waiting on.

Three shapes are here because they are one rule: a literal that is not an end, a
position only a run can resolve, and a negative one that counts further back than -1.

**python runs both and both linters are content**, so this is fastidious's own call -
and without it the position is silently dropped, taking an element the author did not
ask for.

The expected diagnostics are checked in beside this file.
"""


def main() -> None:
    """Ask for a position that is neither end"""
    values = [1, 2, 3, 4]
    where = 1
    print(values.pop(2))
    print(values.pop(where))
    print(values.pop(-2))


if __name__ == '__main__':
    main()
