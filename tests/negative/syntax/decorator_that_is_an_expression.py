"""Verify that a decorator is a name

python accepts any expression after the '@', a bracketed one included. fastidious
reads a decorator by its name, which is what says what the c++ should be, and a name
is all it accepts there.

The expected diagnostic is checked in beside this file.
"""


class Counter:
    """Knows where counting starts"""

    @(staticmethod)
    def start() -> int:
        """Where counting starts"""
        return 1


def main() -> None:
    """Print where counting starts"""
    print(Counter.start())


if __name__ == '__main__':
    main()
