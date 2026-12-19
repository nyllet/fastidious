"""Nested functions that use the names of the functions around them

The lambda a nested function becomes captures each such name by reference, because
python reads it when the call is made rather than when the def runs: a name changed
between the two is seen changed. A lambda between the use and the name captures it
too, and in a method 'self' is captured as 'this'. A constant is declared static
instead, which a lambda reaches without capturing it.
"""


class Box:
    """A box of a size"""

    def __init__(self, size: int) -> None:
        """Make it"""
        self.size = size

    def grown(self, extra: int) -> int:
        """Its size grown, from a nested function"""

        def plus(value: int) -> int:
            return value + self.size + extra

        return plus(1)

    def doubled(self) -> int:
        """Its size doubled, two nested functions down"""

        def twice() -> int:
            def inner() -> int:
                return self.size * 2

            return inner()

        return twice()


def put(items: list[int]) -> None:
    """Add to a list from a nested function"""

    def add() -> None:
        items.append(len(items))

    add()
    add()


def total(count: int) -> int:
    """Read a parameter, a variable and a sibling, the variable after it has changed"""
    base = 10
    names: list[str] = []

    def add(value: int) -> int:
        names.append(str(value))
        return value + base + count

    def both(value: int) -> int:
        def deeper() -> int:
            return add(value) + base

        return deeper()

    base = 20
    result = both(1) + add(2)
    print(names)
    return result


def labelled(count: int) -> str:
    """Read a constant of the function around, which c++ need not capture"""
    unit = 5

    def label(value: int) -> str:
        reached = value * unit
        return f"{reached} in steps of {unit}"

    return label(count)


def main() -> None:
    """Call each, and capture a name of main"""
    print(Box(3).grown(4))
    print(Box(3).doubled())
    items: list[int] = []
    put(items)
    print(items)
    print(total(1))
    print(labelled(3))
    greeting = "hello"

    def greet(name: str) -> str:
        return greeting + " " + name

    print(greet("ada"))


if __name__ == '__main__':
    main()
