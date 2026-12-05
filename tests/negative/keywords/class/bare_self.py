"""'self' standing on its own rather than in front of a member

`self` is the instance in python and may stand anywhere a value may. Here it is the
dropped first parameter of a c++ member function, written `this->` and only in front
of a member - so a bare one reaches the generated c++ as *'self' was not declared in
this scope*, about a name the author did not write.

**Each method uses `self` properly as well**, which is what makes this file about the
bare one. Without that the rule next door fires first - a method that never uses the
instance is refused where it is declared - and these lines would never be reached, so
the file would pass for the wrong reason.

`__enter__`'s `return self` is deliberately **not** refused: lowering drops it, a
constructor having nothing to return, and
`tests/regression/keywords/custom_context_manager.py` relies on that. `Guard` below
holds both halves of that distinction - the `return self` it ends with is accepted and
the bare one in the line above it is not, which is the part worth having a test for,
since exempting the whole method rather than the return is the easy mistake.

**The linters split**: mypy refuses the three that do arithmetic on an instance or
measure one, and accepts `print(self)`, which python runs and prints as
`<__main__.Dog object at ...>`; pylint scores the whole file 10.00/10. So the printed
one is fastidious's own call, on the same argument that refuses printing anything else
c++ has no spelling for.

The expected diagnostics are checked in beside this file.
"""


class Dog:
    """A dog with a name"""

    def __init__(self, name: str) -> None:
        """Remember the name"""
        self.name = name

    def described(self) -> None:
        """Use the instance properly, then on its own"""
        print(self.name)
        print("it is " + self)

    def shown(self) -> None:
        """The same, printing the instance itself"""
        print(self.name)
        print(self)

    def counted(self) -> None:
        """The same, passing the instance on"""
        print(self.name)
        print(len(self))


class Guard:
    """A block that announces itself"""

    def __init__(self, label: str) -> None:
        """Remember the label"""
        self.label = label

    def __enter__(self) -> Guard:
        """Announce the start, naming the instance where the label was meant"""
        print("entered " + self)
        return self

    def __exit__(self, _kind: object, _value: object, _trace: object) -> None:
        """Announce the end"""
        print("left " + self.label)


def main() -> None:
    """Call all three, then open the guard"""
    dog = Dog("Rex")
    dog.described()
    dog.shown()
    dog.counted()
    with Guard("the block") as guard:
        print(guard.label)


if __name__ == '__main__':
    main()
