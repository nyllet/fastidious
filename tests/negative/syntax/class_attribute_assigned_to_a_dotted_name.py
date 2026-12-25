"""A class attribute assigned to something that is not a plain name

**python rejects this too** - `NameError: name 'legs' is not defined` while the class
body runs - so fastidious is not being stricter here, only earlier. pylint reports
E0602 undefined-variable.

Two diagnostics come out, both while parsing, and they say different things:

    an attribute is only ever set through 'self' ...   the assignment's own rule
    A class attribute must be assigned to a plain name ClassDef's constructor

The second comes from `ClassDef`'s constructor, which checks that the left side of a
class attribute is a plain name. The companion `continue` further down `cloneAsIr()` -
the one commented "already reported while parsing" - is the other end of the same path.

The expected text here comes from the **parser** rather than from a later pass, which
makes this file the one that would notice if `yy::parser::error` started writing colour
escapes into a redirected stream.
"""


class Dog:
    """A dog whose attribute is not a plain name"""

    legs.count = 4

    def __init__(self, name: str) -> None:
        """Name this dog"""
        self.name = name


def main() -> None:
    """Build one"""
    dog = Dog("Rex")
    print(dog.name)


if __name__ == '__main__':
    main()
