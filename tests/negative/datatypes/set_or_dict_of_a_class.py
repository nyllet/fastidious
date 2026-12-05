"""A set or a dict asked to hold an instance of a class

A list and a tuple move what they are given, which a class allows - see
tests/regression/data_types/a_list_of_objects_that_end.py. The other two cannot, and
both reasons were measured against the generated c++ rather than argued:

    a set     std::unordered_set hashes its element, and there is nothing in a c++
              value to hash - 'hash function must be copy constructible', the
              std::hash for a class being deleted
    a dict    fastidious::dict makes an entry by building an empty value and assigning
              over it, and a class with a constructor of its own has no empty form

**A destructor has nothing to do with it.** `Dog` has none and fails both ways, and
`Noisy` ends with a `__del__` and fails for the same two reasons, which is why one
rule answers for both.

Five shapes reach it: a declared parameter, a declared set, a set literal with nothing
declared, a declared dict, and a dict literal with nothing declared. **The last was the
one that escaped**, a dict literal having never been measured against what it holds
where a list and a set literal both were.

**python runs this program, `mypy --strict` is clean and pylint scores it 10.00/10**,
so the refusal is fastidious's own.

The expected diagnostics are checked in beside this file.
"""


class Dog:
    """A dog with a name"""

    def __init__(self, name: str) -> None:
        self.name = name


class Noisy:
    """Say something as it ends"""

    def __init__(self, label: str) -> None:
        self.label = label

    def __del__(self) -> None:
        """Announce the end of this object"""
        print(self.label)


def count_them(kennel: set[Dog]) -> int:
    """Count what it is given"""
    return len(kennel)


def main() -> None:
    """Ask for a class in a set and in a dict, declared and inferred"""
    declared: set[Dog] = {Dog('a')}
    inferred = {Dog('b')}
    valued: dict[str, Dog] = {'c': Dog('c')}
    keyed = {Dog('d'): 'd'}
    ending: set[Noisy] = {Noisy('e')}
    print(count_them(declared) + len(inferred) + len(valued) + len(keyed) + len(ending))


if __name__ == '__main__':
    main()
