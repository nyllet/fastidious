"""Class attributes TypeInferenceVisitor refuses

`species: str = 42` is ordinary python that **mypy rejects** (`Incompatible types in
assignment`), and `nickname = None` is everyday python that mypy and pylint both
accept. Without these rules it is the c++ compiler that complains, two stages later
and about a language the author did not write.

What they have in common is that both need a *type* to answer: what a None may be
assigned to depends on what the name was declared as. That is why the rules
SemanticValidator owns have a file of their own - `main` stops after a pass reports,
so one file cannot show both.

The accepting side is tests/regression/keywords/class_attribute_declared_types.py.
"""


class Dog:
    """A dog with two badly declared attributes"""

    species: str = 42
    nickname = None

    def __init__(self, name: str) -> None:
        """Name this dog"""
        self.name = name


def main() -> None:
    """Build one and read it back"""
    dog = Dog("Rex")
    print(dog.name)
    print(dog.species)


if __name__ == '__main__':
    main()
