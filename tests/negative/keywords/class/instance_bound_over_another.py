"""A name bound to a second object of a class that ends with a destructor

Such a class has its copies deleted - a release that runs twice is worse than a compile
error - so c++ has nothing to assign over the first object with, and the generated line
draws `use of deleted function 'Noisy& Noisy::operator=(const Noisy&)'`.

The semantics differ as well: python ends the first object on the line that rebinds the name,
its last reference having gone:

    held = Noisy('one')
    held = Noisy('two')     python prints 'gone: one' HERE

A destructor runs when the block ends, not when a name stops pointing at the object, so
even a translation that compiled would print that line somewhere else. Both halves say
the same thing: the second object wants a name of its own.

`__enter__`/`__exit__` puts the same destructor on a class, so a context manager rebound
is the same mistake - both are below, and one rule reports them.

**python runs this, `mypy --strict` is clean and pylint scores it 10.00/10**, so the
refusal is fastidious's own. The same question asked of an element rather than of a
name is next door, tests/negative/datatypes/element_of_a_list_that_ends_assigned_over.py.

The expected diagnostics are checked in beside this file.
"""


class Noisy:
    """Say something as it ends"""

    def __init__(self, label: str) -> None:
        self.label = label

    def __del__(self) -> None:
        """Announce the end of this object"""
        print(self.label)


class Guard:
    """Guard a block"""

    def __init__(self, label: str) -> None:
        self.label = label

    def __enter__(self) -> Guard:
        """Announce the start of the block"""
        print('entered ' + self.label)
        return self

    def __exit__(self, _kind: object, _value: object, _trace: object) -> None:
        """Announce the end of the block"""
        print('left ' + self.label)


def main() -> None:
    """Bind each name twice"""
    held = Noisy('one')
    print(held.label)
    held = Noisy('two')
    print(held.label)
    kept = Guard('first')
    print(kept.label)
    kept = Guard('second')
    print(kept.label)


if __name__ == '__main__':
    main()
