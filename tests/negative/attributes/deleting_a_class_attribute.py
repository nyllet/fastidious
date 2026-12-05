"""Verify that a class attribute cannot be deleted

python lets a class lose an attribute at runtime: `del Dog.species` is allowed, and
the class carries on without it. In c++ a member is part of what the class *is*, so
there is nothing to remove - a name is declared in the class or it is not.

**The rule is the one `deleting_an_instance_attribute.py` reaches** for an attribute of
an instance. The receiver differs, the message does not, and the reasoning is if
anything plainer here: a class attribute becomes a `static inline const` or
`static inline constexpr` member, and a static member is not something an instance is
carrying around.

The expected diagnostic is checked in beside this file.
"""


class Dog:
    """A dog"""

    species = "Canis familiaris"

    def __init__(self, name: str) -> None:
        """Name the dog"""
        self.name = name

    def describe(self) -> str:
        """Say what this dog is called"""
        return self.name


def main() -> None:
    """Delete the attribute the class declares"""
    rex = Dog("Rex")
    print(rex.describe())
    del Dog.species


if __name__ == '__main__':
    main()
