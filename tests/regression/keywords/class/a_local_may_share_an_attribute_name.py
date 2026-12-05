"""A local or a parameter whose name the class also uses

python resolves a name local -> enclosing function scopes -> module and never looks in
a class body, so a method's own `species` is a **local** and the class keeps its own.
The two never meet, and the last line is what says so: the class still answers what it
was built with.

This is the other half of
tests/negative/keywords/class/attribute_reached_by_its_bare_name.py. The rule there
refuses a bare name that only the class body declares; it must leave a name the method
declares for itself alone, and the two differ in nothing but which scope binds the name.

A parameter is here for the same reason one line further out: it binds the name before
the body starts, and a rule that asked the class first would reach past it.

**The generated c++ renames rather than shadowing.** c++ puts a class's members in
scope inside a member function where python does not, so a parameter named after the
attribute it sets would shadow it although the python keeps the two apart - and the
shadowing would be fastidious's own doing, not something the author wrote. The member
keeps the python name, `self.x` having to reach it, and the local gives way: `name_`,
`species_`, `legs_`. Every generated project is built with `-Wshadow -Werror`, which is
what holds that.

So what fastidious wrote is checked in beside this file: printing shows the values are
kept apart, and only the pin shows the names are.
"""


class Dog:
    """A dog that shares a species"""

    species = "canine"
    legs = 4

    def __init__(self, name: str) -> None:
        """Remember the name"""
        self.name = name

    def as_a_local(self) -> None:
        """Bind a local the class also has a name for"""
        species = "wolf"
        print(self.name + " is a " + species)

    def as_a_parameter(self, legs: int) -> None:
        """Take a parameter the class also has a name for"""
        print(self.name)
        print(legs)

    def through_self(self) -> None:
        """What the class holds is still reached, the python way"""
        print(self.species)
        print(self.legs)


def main() -> None:
    """Show that a local, a parameter and the attribute are three different things"""
    dog = Dog("Rex")
    dog.as_a_local()
    dog.as_a_parameter(3)
    dog.through_self()
    print(Dog.species)


if __name__ == '__main__':
    main()
