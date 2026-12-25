"""Verify that an attribute cannot be added to an object after it is built

python lets any object grow a new attribute at any time. fastidious does not, because
a c++ class has the members it declares and no others, and the attributes a class has
are collected from what `__init__` assigns to `self`.

**The rule that refuses it is about what may be assigned to**, not about dynamism:
`obj.attr = value` is not an assignment fastidious parses at all, the single exception
being `self.x` inside a method, which is how a class declares its members. The class
of `point` is not known while parsing, so the diagnostic cannot say whether `y` is
new, and says how an attribute is set instead.

The expected diagnostic is checked in beside this file. fastidious reports one error
and stops, so everything written above the assignment has to be something it already
accepts, or the file fails there instead.

`syntax/class_attribute_assigned_to_a_dotted_name.py` reaches the same rule from a
class body and gets two diagnostics; this one is inside a function and gets one.
"""


class Point:
    """A point, with the coordinates it declares in __init__ and no others"""

    def __init__(self) -> None:
        """Declare the coordinates this class has"""
        self.x = 0


def main() -> None:
    """Add a coordinate the class never declared"""
    point = Point()
    point.y = 4
    print(point.y)


if __name__ == '__main__':
    main()
