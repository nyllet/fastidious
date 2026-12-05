"""An attribute or a method the class does not have

Every name a class owns is in its own symbol table: a method is put there where it is
declared, and `self.name = ...` puts the attribute there while the assignment is
parsed. So asking whether a class has a name is a lookup, and the answer is known
before anything is generated - rather than the c++ compiler saying *'class Dog' has no
member named* about a language the author never wrote.

Three spellings are here because they are the same mistake and fastidious sees them at
the same place: calling something the class has not got, reading it, and writing into
what it holds.

**The third has to be asked for separately.** The left of an assignment is never walked
- it may be the very statement that declares the name - so a target reaches none of the
rules the walk applies on its way past, and `self.nosuch[0] = 9` has to put the question
itself. Note it is a subscript that makes it a write into the attribute rather than a
declaration of one: `self.nosuch = 9` sets an attribute, which is a different rule
again.

The check has to live in `TypeInferenceVisitor` rather than in `SemanticValidator`,
because what names the class is the **receiver's type**, and that is not resolved until
this pass.

**mypy refuses all three** - *"Dog" has no attribute "nosuch"* - and pylint reports
`E1101 no-member`, so this sits at the floor.

The expected diagnostics are checked in beside this file.
"""


class Dog:
    """A dog with a name"""

    def __init__(self, name: str) -> None:
        """Remember the name"""
        self.name = name

    def speak(self) -> None:
        """Say it"""
        print(self.name)

    def mark(self) -> None:
        """Write into something the class has not got"""
        self.nosuch[0] = 9
        print(self.name)


def main() -> None:
    """Ask for what is not there"""
    dog = Dog("Rex")
    dog.speak()
    dog.mark()
    dog.nosuch()
    print(dog.missing)


if __name__ == '__main__':
    main()
