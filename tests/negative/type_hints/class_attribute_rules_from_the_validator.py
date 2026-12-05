"""The SemanticValidator rules reach a class attribute too

Companion to class_attribute_of_the_wrong_type.py, which carries the rules
TypeInferenceVisitor owns; these two are SemanticValidator's. All of them depend on the
same thing: `visit(ClassDef)` walking the attributes as well as the methods.

Each is a rule that already applies to a local variable, and a class body is the one
place it could quietly not hold:

- a deprecated python `# type:` comment
- a `# fastidious_type:` directive naming something that is not a c++ type

Both diagnostics are checked in beside this file. **python and pylint accept both** -
they are ordinary comments to them - so these are places fastidious is deliberately
stricter, as its docstring convention requires saying.

The two passes need separate files because `main` stops after a pass reports, so a
rule from the later one would never be reached from here.
"""


class Dog:
    """A dog with two badly declared attributes"""

    legs = 4  # type: int
    width = 0  # fastidious_type: banana

    def __init__(self, name: str) -> None:
        """Name this dog"""
        self.name = name


def main() -> None:
    """Build one and read it back"""
    dog = Dog("Rex")
    print(dog.name)


if __name__ == '__main__':
    main()
