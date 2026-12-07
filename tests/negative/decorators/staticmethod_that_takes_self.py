"""Verify that a '@staticmethod' declaring 'self' is refused

'self' is the instance a method is called on, and the whole of what the decorator says
is that this one is called without an instance. Nothing is passed where the parameter
stands, in python as much as in the static member function it becomes.

**pylint reports it**, as `W0211 bad-staticmethod-argument`, scoring this file
8.57/10, so the refusal is not fastidious's alone. python runs it and mypy --strict is
clean, 'self' being only a parameter name to either of them - which is what makes it
worth refusing rather than leaving: the caller below passes a number where the
instance appears to go, and nothing says so.

The parameter is annotated, where 'self' never is, because mypy wants a type for it
once it is an ordinary parameter. That is the shape of the mistake: the name promises
an instance and everything else about the def says otherwise.
"""


class Counter:
    """A counter"""

    @staticmethod
    def bumped(self: int, step: int) -> int:
        """Answer a step past what it is given"""
        return self + step


def main() -> None:
    """Call the static method"""
    print(Counter.bumped(1, 5))


if __name__ == '__main__':
    main()
