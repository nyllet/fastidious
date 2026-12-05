"""A list of objects that end is torn down from the front, where python starts at the back

python frees a list's elements from the last to the first; a `std::vector` destroys its
elements from the first to the last. So a list still holding two objects of a class that
ends announces them in the other order, and no translation of a list into a standard c++
container avoids it - a `std::deque` does the same.

**Only a `__del__` that prints can see it.** A destructor that releases something runs
exactly as many times in both languages and on the same objects; what differs is which
of two independent ends happens first.

python prints `gone beta` then `gone alpha`; the generated program prints `gone alpha`
then `gone beta`, which is what `.expected` holds.

Keeping one object in the list is what a regression test does instead -
tests/regression/data_types/a_list_of_objects_that_end.py - since with one there is no
order to disagree about.
"""


class Noisy:
    """Say something as it ends"""

    def __init__(self, label: str) -> None:
        self.label = label

    def __del__(self) -> None:
        """Announce the end of this object"""
        print('gone ' + self.label)


def main() -> None:
    """Leave two of them in a list"""
    kept: list[Noisy] = [Noisy('alpha'), Noisy('beta')]
    print(len(kept))


if __name__ == '__main__':
    main()
