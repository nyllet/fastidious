"""An attribute cannot be deleted

`del dog.name` removes the attribute from that one instance in python, leaving other
instances of the same class untouched. c++ has no such thing: an attribute is part of
what the class **is**, decided once for every instance, so there is nothing to remove.

Set it to another value if it needs to change, or hold a dict if the members really
vary from instance to instance - that is the structure python is imitating here.

**python accepts this**, and so do mypy and pylint. It is refused for the same reason
`dynamic_attributes.py` is: fastidious translates a class into a c++ class, and a c++
class has a fixed shape.
"""


class Dog:
    """A dog with a name"""

    def __init__(self) -> None:
        """Give it a name"""
        self.name = "rex"


def main() -> None:
    """Take the name away again"""
    dog = Dog()
    del dog.name
    print("gone")


if __name__ == '__main__':
    main()
