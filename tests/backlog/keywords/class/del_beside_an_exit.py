"""A class with both a `__del__` and an `__exit__`

**Refused today**, because each of them becomes the destructor and a class has one of
those. One destructor can hold both - each body in an anonymous block of its own, so
their locals cannot collide - and that is the translation this file waits for.

What it costs is *when* `__del__` runs, measured both ways rather than argued:

    nothing after the block     python  entered / inside / left / gone
                                c++     entered / inside / left / gone

    print('after') under it     python  entered / inside / left / after / gone
                                c++     entered / inside / left / gone / after

python ends the object when the last name for it goes, which is the end of the
function rather than the end of the block, where a destructor runs. **This file has
nothing after the `with`**, which is what makes it promotable: there the two moments
coincide and `gone` lands in the same place either way. A program with a statement
under the block is a different question, and this translation would answer it wrongly.

python runs this program, `mypy --strict` is clean and pylint scores it 10.00/10.

The rule next door asks a different question of the same class - that `__enter__` and
`__exit__` come as a pair, tests/negative/keywords/half_a_context_manager.py.
"""


class Both:
    """Guard a block and announce its own end"""

    def __init__(self, label: str) -> None:
        self.label = label

    def __enter__(self) -> Both:
        """Announce the start of the block"""
        print('entered ' + self.label)
        return self

    def __exit__(self, _kind: object, _value: object, _trace: object) -> None:
        """Announce the end of the block"""
        print('left ' + self.label)

    def __del__(self) -> None:
        """Announce the end of the object"""
        print('gone ' + self.label)


def main() -> None:
    """Run a block under it"""
    with Both('the block') as held:
        print('inside ' + held.label)


if __name__ == '__main__':
    main()
