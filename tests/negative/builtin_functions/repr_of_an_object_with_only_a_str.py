"""Verify that repr() is not asked of an object whose class has only a __str__

python would write '<__main__.Thing object at 0x7f...>', its class and an address that
changes from run to run, and the class has nothing the c++ could call instead.

The expected diagnostic is checked in beside this file.
"""


class Thing:
    """Something with a number"""

    def __init__(self) -> None:
        """Start at one"""
        self.number = 1

    def __str__(self) -> str:
        """The number"""
        return f"{self.number}"


def main() -> None:
    """Keep the repr of a thing, and print it"""
    shown = repr(Thing())
    print(shown)


if __name__ == '__main__':
    main()
