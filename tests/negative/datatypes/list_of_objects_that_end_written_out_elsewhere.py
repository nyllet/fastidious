"""A list of a class that ends, written out where it is not being declared

Such a list is built one object at a time - a braced literal goes through an
`std::initializer_list`, whose elements are const and are copied out of it - and the
lines that do that have nowhere to go except the statement declaring the list. So the
literal is accepted where it gives the list its name and nowhere else.

Three positions that are not that: an argument, a return, and a list inside a list.

**python runs this, `mypy --strict` is clean and pylint scores it 10.00/10**, so the
refusal is fastidious's own. The way out is in the message: give the list a name first,
which is what tests/regression/data_types/a_list_of_objects_that_end.py does.

The expected diagnostics are checked in beside this file.
"""


class Noisy:
    """Say something as it ends"""

    def __init__(self, label: str) -> None:
        self.label = label

    def __del__(self) -> None:
        """Announce the end of this object"""
        print(self.label)


def count_them(kept: list[Noisy]) -> int:
    """Count what it is given"""
    return len(kept)


def make_them() -> list[Noisy]:
    """Answer a list of them"""
    return [Noisy('beta')]


def main() -> None:
    """Write one out where no name is being given"""
    print(count_them([Noisy('alpha')]))
    print(len(make_them()))
    nested: list[list[Noisy]] = [[Noisy('gamma')]]
    print(len(nested))


if __name__ == '__main__':
    main()
