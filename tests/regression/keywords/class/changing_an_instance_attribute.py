"""Changing a container the constructor built

An attribute set in `__init__` is the instance's own: each object gets one, and nothing
is shared, so there is no reason it cannot change. Every way fastidious has of changing
a container is used below on one.

This is the other half of
tests/negative/keywords/class/changing_a_class_attribute.py, where the same operations
are refused because the container is declared in the class body and every instance
shares it. The two files differ in **where the container is declared** and nowhere else,
which is what says the rule asks that question rather than refusing every change.

A subscript is what tells the two shapes apart: `self.scores[key] = 2` changes what the
attribute holds, where `self.scores = {}` would replace the attribute itself - which a
method may not do either, by the rule that an attribute is set at the top level of
`__init__`.

Handing one to a function that changes it is among the ways used here. The function is
declared above the class's own source, so a method can reach it, and the container
travels by plain reference because the body changes it - which is the same question the
refusing half asks of a container the class body declares.

Nothing here prints a set directly: python iterates one in the order its hashes give,
which is not the same from run to run, so only its size is asked for.
"""


def shed(values: list[int]) -> None:
    """Take the last element away from what it was handed"""
    values.pop()


class Bag:
    """A bag that builds three containers of its own"""

    def __init__(self) -> None:
        """Start each of the three with something in it"""
        self.values = [1, 2, 3]
        self.tags = {1, 2}
        self.scores = {"alpha": 1, "beta": 2}

    def rummage(self) -> None:
        """Change each of the three, every way there is"""
        self.values.append(4)
        self.values.pop()
        self.values[0] = 9
        self.tags.add(9)
        self.tags.discard(1)
        self.scores["gamma"] = 3
        del self.scores["alpha"]
        shed(self.values)

    def report(self) -> None:
        """Print what each of the three holds now"""
        print(self.values[0])
        print(len(self.values))
        print(len(self.tags))
        print(len(self.scores))


def main() -> None:
    """Change what one instance carries, and read it back"""
    bag = Bag()
    bag.rummage()
    bag.report()


if __name__ == '__main__':
    main()
