"""`sorted()` and `set()` given a list of class instances

Both walk what they are given and build something new out of it, and neither can be
built out of a class - for two different reasons, each measured against the generated
c++ rather than argued:

    sorted()  copies and runs std::ranges::sort, which orders what it holds:
              'no match for call to (std::ranges::less) (Dog&, Dog&)'
    set()     hashes its elements, and there is nothing in a c++ value to hash:
              'hash function must be copy constructible'

**The two sit at different heights, which is why the messages differ.** mypy refuses
`sorted()` here - *Value of type variable "SupportsRichComparisonT" of "sorted" cannot
be "Dog"* - so that half is the floor. python only raises once there are two elements
to compare, a one-element list being sorted without comparing anything at all, so the
rule cannot be written from what python does. mypy and pylint are both content with
`set()`, and python runs it, so that half is fastidious's own call and rests on the
same argument as a declared `set[Dog]` next door,
tests/negative/datatypes/set_or_dict_of_a_class.py.

A list of them is what works - tests/regression/data_types/a_list_of_objects_that_end.py
- and the ordering half is waiting on something real:
tests/backlog/data_types/ordering_a_class.py.

The expected diagnostics are checked in beside this file.
"""


class Dog:
    """A dog with a name"""

    def __init__(self, name: str) -> None:
        self.name = name


def main() -> None:
    """Ask for both over the same list"""
    kennel: list[Dog] = [Dog('rex'), Dog('fido')]
    ordered = sorted(kennel)
    seen = set(kennel)
    print(len(ordered) + len(seen))


if __name__ == '__main__':
    main()
