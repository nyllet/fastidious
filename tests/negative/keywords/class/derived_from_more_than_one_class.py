"""Verify that a class derives from one other class at most

c++ can derive from several, but python's method resolution order decides which
base's method a name means, and that has no c++ counterpart to be written as. It is
not understood yet. mypy and pylint accept it.

The expected diagnostic is checked in beside this file.
"""


class Named:
    """Something with a name"""

    def __init__(self, name: str) -> None:
        """Remember the name"""
        self.name = name

    def greeting(self) -> str:
        """Say hello"""
        return f"Hello, {self.name}."


class Weighed:
    """Something with a weight"""

    def weight(self) -> int:
        """Say how heavy"""
        return 3

    def heavier(self, other: int) -> int:
        """Say how much heavier than something else"""
        return self.weight() - other


class Parcel(Named, Weighed):
    """Something with a name and a weight"""

    def label(self) -> str:
        """Say what this is and how heavy"""
        return f"{self.name}: {self.weight()}"


def main() -> None:
    """Label a parcel"""
    print(Parcel("books").label())


if __name__ == '__main__':
    main()
