"""Verify that a method cannot be called on the class that declares it

The method here takes 'self' and uses it, so it is a method fastidious accepts. What
is refused is the call: python's unbound form leaves 'self' with nothing to bind to.
**mypy and pylint both object** - `Missing positional argument "self"` and `E1120
no-value-for-parameter` - and c++ has no call of that shape at all, a member function
needing an object to act on.

The expected diagnostic is checked in beside this file.
"""


class Counter:
    """A counter"""

    def __init__(self) -> None:
        """Start at zero"""
        self.total = 0

    def bumped(self, step: int) -> int:
        """Answer the total plus a step"""
        return self.total + step


def main() -> None:
    """Call the method through the class rather than through an instance"""
    print(Counter.bumped(5))


if __name__ == '__main__':
    main()
