"""A list given an object of a class that ends which it did not build

python puts that very object into the list, so the name and the list mean one object and
`__del__` runs once. c++ copies what it is given, and a class that ends has its copies
deleted - so the generated code does not compile, and would mean something else if it
did.

Both ways of handing one over are here: written into the literal, and appended
afterwards.

**python runs this, `mypy --strict` is clean and pylint scores it 10.00/10**, so the
refusal is fastidious's own. The way out is in the message - build the object where the
list is - which is what tests/regression/data_types/a_list_of_objects_that_end.py does.

The expected diagnostics are checked in beside this file.
"""


class Noisy:
    """Say something as it ends"""

    def __init__(self, label: str) -> None:
        self.label = label

    def __del__(self) -> None:
        """Announce the end of this object"""
        print(self.label)


def main() -> None:
    """Hand a list an object that already has a name"""
    held = Noisy('alpha')
    written = [held]
    appended: list[Noisy] = []
    appended.append(held)
    print(len(written) + len(appended))


if __name__ == '__main__':
    main()
