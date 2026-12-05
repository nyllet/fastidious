"""A second name for an object of a class that ends, and for the list holding them

python lets both names mean the one object and runs `__del__` once, when the last of
them goes. **A const reference is the translation that says exactly that**, and it was
built by hand against the generated class - copies deleted, the move leaving the source
inert, the destructor guarded - and run:

    const Noisy& second = held;
    const std::vector<Noisy>& both = kept;

It compiles clean under `-Wall -Wextra -Wpedantic -Werror` and prints what python
prints, byte for byte, this program included.

**What it waits for is lowering deciding that an assignment whose value already exists
is a name for it rather than a copy of it**, and writing the declaration as a
reference. Today every such assignment is refused, the generated c++ having no copy to
give for a class that ends.

**It would close a standing difference as well**, the one in tests/backlog/README.md
saying two names for one container are two containers here: `both` really would be
`kept` rather than a copy of it. What it must not reach is an element of a list, where
a reference stops meaning the object as soon as the list grows - refused for good, and
measured, in tests/negative/datatypes/second_name_for_a_list_element.py.

python runs this program and prints `alpha` and `1`, then `beta` and `alpha` as the two
objects end.
"""


class Noisy:
    """Say something as it ends"""

    def __init__(self, label: str) -> None:
        self.label = label

    def __del__(self) -> None:
        """Announce the end of this object"""
        print(self.label)


def main() -> None:
    """Name an object twice, and a list twice"""
    held = Noisy('alpha')
    kept: list[Noisy] = [Noisy('beta')]
    second = held
    both = kept
    print(second.label)
    print(len(both))


if __name__ == '__main__':
    main()
