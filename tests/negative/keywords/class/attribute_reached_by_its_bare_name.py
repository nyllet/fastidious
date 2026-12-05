"""A class attribute or method reached by its bare name

python resolves a name local -> enclosing function scopes -> module, and **never looks
in a class body**: that is why a method reaches what the class holds as `self.x`. c++
does look, so without a rule here a bare `species` inside a method finds the attribute
and the program quietly means something python refuses outright.

Both shapes are here because they are one lookup: an attribute and a method live in the
same table and are found the same way.

**python raises NameError for both and mypy reports them**, so this sits at the floor -
and python's own message is where the wording comes from: *name 'species' is not
defined. Did you mean: 'self.species'?*

The difference this closes was a **silent wrong answer**, which outranks a program that
does not compile: `print(species)` printed `canine` where python stops with a traceback
and exits 1.

tests/regression/keywords/class/a_local_may_share_an_attribute_name.py is the other
half, where a method binds a local of its own that happens to share the name - which
python allows and which this rule must not refuse.

The expected diagnostics are checked in beside this file.
"""


class Dog:
    """A dog that shares a species"""

    species = "canine"

    def __init__(self, name: str) -> None:
        """Remember the name"""
        self.name = name

    def noise(self) -> str:
        """Answer what it says"""
        return self.name + " says woof"

    def describe(self) -> None:
        """Reach the attribute and the sibling without saying self"""
        print(self.name)
        print(species)
        print(noise())


def main() -> None:
    """Build one and describe it"""
    dog = Dog("Rex")
    dog.describe()


if __name__ == '__main__':
    main()
