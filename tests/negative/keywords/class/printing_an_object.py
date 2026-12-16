"""Verify that an object whose class has neither __str__ nor __repr__ is not printed

python prints such an object as '<__main__.Thing object at 0x7f...>', its class and
an address that changes from run to run. In c++ it would be 'std::cout << thing', and
the class has no operator<< for that to call, so the program would not compile.
An f-string placeholder is the same shape.

python, mypy --strict and pylint are all content with it, so the argument is the
generated c++ alone. An exception is the one class that prints: it is written as the
message it carries.

The expected diagnostic is checked in beside this file.
"""


class Thing:
    """Something with a number"""

    def __init__(self) -> None:
        """Start at one"""
        self.number = 1

    def doubled(self) -> int:
        """Answer twice the number"""
        return self.number * 2

    def halved(self) -> float:
        """Answer half the number"""
        return self.number / 2


def main() -> None:
    """Print a thing"""
    thing = Thing()
    print(thing.doubled(), thing.halved())
    print(thing)


if __name__ == '__main__':
    main()
