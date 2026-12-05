"""An attribute called as though it were a method

`self.total()` asks c++ to call an int, which has no `operator()`. python raises
`TypeError: 'int' object is not callable` and mypy refuses it while reading, so this is
not a place fastidious is stricter than its linters.

The rule about a plain name that is not a function cannot answer this one. Only a name
or a member access may stand before the brackets, and a member access is how every
method is called - so what the attribute *is* decides it, which the class's own symbol
table holds and only the pass that resolves the receiver can reach.
"""


class Counter:
    """A counter that can report on itself"""

    def __init__(self, total: int) -> None:
        """Start at the total given"""
        self.total = total

    def doubled(self) -> int:
        """Answer twice the total"""
        return self.total()


def main() -> None:
    """Build one and ask it"""
    counter = Counter(3)
    print(counter.doubled())


if __name__ == '__main__':
    main()
