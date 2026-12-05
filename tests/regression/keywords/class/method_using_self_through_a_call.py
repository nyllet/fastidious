"""A method may reach the instance only by calling another method on it

`self.doubled()` is a use of `self` as much as `self.total` is, and fastidious refuses
a method that never uses the instance - so the one has to count as well as the other.
The call is the easy one to miss: the receiver sits inside the callee of a call rather
than in the body of an expression, so a walk that skips a call's callee never sees it.

The generated c++ has the same shape, `this->doubled()` being how a member function
reaches another, and cppcheck would answer `functionStatic` for a member function that
reached nothing.
"""


class Counter:
    """A counter that can report on itself"""

    def __init__(self, total: int) -> None:
        """Start at the total given"""
        self.total = total

    def doubled(self) -> int:
        """Answer twice the total"""
        return self.total * 2

    def report(self) -> int:
        """Answer the doubled total, reaching the instance only through a call"""
        return self.doubled()


def main() -> None:
    """Ask a counter to report"""
    counter = Counter(21)
    print(counter.report())


if __name__ == '__main__':
    main()
