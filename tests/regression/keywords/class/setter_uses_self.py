"""Assigning to an attribute is a use of the instance

`self.name = name` reaches the instance exactly as `print(self.name)` does, and
fastidious refuses a method that never uses it - so a setter has to count. It is the
easy one to miss: the rule is fed by the walk over a member access, and the left of an
assignment is deliberately never walked, a name there being one the statement may be
declaring.

The generated c++ is `this->name = name`, which cppcheck accepts: `functionStatic` is
answered for a member function that reaches nothing, and this one reaches a member.
"""


class Dog:
    """A dog that can be renamed"""

    def __init__(self, name: str) -> None:
        """Remember the name"""
        self.name = name

    def rename(self, chosen: str) -> None:
        """Take a new name, reaching the instance only by assigning to it"""
        self.name = chosen

    def shown(self) -> None:
        """Print the name"""
        print(self.name)


def main() -> None:
    """Rename a dog and print the new name"""
    dog = Dog('Rex')
    dog.rename('Bella')
    dog.shown()


if __name__ == '__main__':
    main()
