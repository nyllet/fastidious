"""A slice of a list of objects that end

Valid python, and mypy --strict and pylint accept it. python's slice is a new list
holding the very objects the first one holds, and runs each __del__ once when the
last of the two lets go. An object of a class that ends has one owner in c++, and
neither a copy nor a second owner to give, so the slice is refused where it is
written - bound to a name or not.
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
    """Slice a list of them"""
    noisy = [Noisy('a'), Noisy('b')]
    print(len(noisy[1:]))


if __name__ == '__main__':
    main()
