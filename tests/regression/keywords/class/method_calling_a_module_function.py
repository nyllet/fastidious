"""A method calls a function the module declares

A class is written into a header of its own, which the module source includes above
everything it declares - so a method body left in that header would be compiled before
the function it calls had been declared anywhere. The bodies are written to a source
file of their own instead, which declares what the module has before it defines the
methods.

**What this catches**: with the bodies back in the header the generated project does not
build, 'twice' not having been declared at the point the method calls it.
"""


def twice(number: int) -> int:
    """answer twice the number"""
    return number + number


class Counter:
    """a counter that doubles"""

    def __init__(self) -> None:
        """start at three"""
        self.size = 3

    def show(self) -> None:
        """print twice the count"""
        print(twice(self.size))


def main() -> None:
    """count through a module level function"""
    counter = Counter()
    counter.show()


if __name__ == '__main__':
    main()
