"""An object of a class standing on its own as a condition

NOT SUPPORTED YET. fastidious rejects this with

    an object of class 'Basket' cannot stand on its own as an if condition. python
    calls one true unless it says otherwise with __bool__ or __len__, and neither is
    understood yet - compare it with something instead

python calls every object true unless the class says otherwise, and a class says so
two ways:

    __bool__    answers the question directly. c++ spells it 'explicit operator bool',
                and explicit is the right one - python does not convert an object to a
                number either
    __len__     answers it by counting, an object being false when it has nothing in
                it. c++ has no such convention, so this one is a rewrite rather than a
                rename: the condition becomes a call to whatever __len__ became

Both are the same shape of work as __enter__/__exit__ for a with statement, and want
deciding together - see tests/regression/keywords/custom_context_manager.py.

The containers python builds in already work, `if values:` becoming
`if (!values.empty())` - see tests/regression/data_types/truthiness.py. A tuple is
refused for good rather than for now, its answer being a constant; see
tests/negative/datatypes/a_tuple_as_a_condition.py.
"""


class Basket:
    """A basket with things in it"""

    def __init__(self, size: int) -> None:
        """Remember how much is in the basket"""
        self.size = size

    def __len__(self) -> int:
        """A basket is false when it holds nothing"""
        return self.size


def main() -> None:
    """Ask a basket whether it holds anything"""
    basket = Basket(2)
    if basket:
        print('the basket holds something')
    empty = Basket(0)
    if empty:
        print('this one should not print')


if __name__ == '__main__':
    main()
