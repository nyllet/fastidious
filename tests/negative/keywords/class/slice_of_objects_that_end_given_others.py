"""A slice of a list of objects that end, given the objects of another list

Valid python, and mypy --strict and pylint accept it. python's list would share
the objects with the other one. An object of a class that ends has one owner in
c++, and neither a copy nor a second owner to give, so the assignment is refused.
Deleting a slice of such a list needs neither, and is accepted.
"""


class Noisy:
    """Say when it ends"""

    def __init__(self, label: str) -> None:
        """Name it"""
        self.label = label

    def __del__(self) -> None:
        """Say that it ends"""
        print('end ' + self.label)


def main() -> None:
    """Give a slice of one list the objects of another"""
    noisy = [Noisy('a'), Noisy('b')]
    others = [Noisy('c')]
    noisy[:1] = others
    print(len(noisy), len(others))


if __name__ == '__main__':
    main()
