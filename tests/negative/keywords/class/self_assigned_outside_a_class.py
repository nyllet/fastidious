"""Verify that 'self.x = ...' outside a class is refused

`self` is only a name, so a module function may have a parameter called it, and python
runs this until the assignment raises AttributeError - an int has no attribute to set.
mypy says so too. fastidious reads 'self.' as an attribute of the class being defined,
and here there is none.

The expected diagnostic is checked in beside this file.
"""


def setup(self: int) -> None:
    """Set an attribute on a parameter that only happens to be called self"""
    self.value = 1


def main() -> None:
    """Call it"""
    setup(2)


if __name__ == '__main__':
    main()
