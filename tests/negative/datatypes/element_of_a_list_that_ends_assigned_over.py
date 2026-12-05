"""An element of a list of a class that ends, assigned over

python ends the object that was in that position on this very line, its last reference
having gone. c++ assigns over it, which runs no destructor at all - so the object the
list held would never announce its end. A class that ends has no assignment to be
written with either, so the generated c++ does not compile.

It is the element's half of the question tests/negative/keywords/class/instance_bound_over_another.py
asks about a name.

**python runs this, `mypy --strict` is clean and pylint scores it 10.00/10**, so the
refusal is fastidious's own. The way out is to build the list with what it should hold,
which is what tests/regression/data_types/a_list_of_objects_that_end.py does.

The expected diagnostic is checked in beside this file.
"""


class Noisy:
    """Say something as it ends"""

    def __init__(self, label: str) -> None:
        self.label = label

    def __del__(self) -> None:
        """Announce the end of this object"""
        print(self.label)


def main() -> None:
    """Put another object in the position the first one has"""
    kept: list[Noisy] = [Noisy('alpha')]
    kept[0] = Noisy('beta')
    print(len(kept))


if __name__ == '__main__':
    main()
