"""A module imported whole, its function, constant and class reached through its name

c++ has no module of that name to reach into: an imported module's functions, classes
and constants are declared with no namespace around them, as `from shapes import unit`
would name them. So `shapes.unit()` is written `unit()`, and what it reaches brings its
own header - the module's for a function or a constant, the class's own for a class.
"""
import sys

import shapes


def main() -> None:
    """Build squares through the module, and read its constant"""
    square = shapes.Square(len(sys.argv) + 1)
    print(square.area(), shapes.SIDES)
    print(shapes.unit().area(), shapes.Square(3).area())


if __name__ == '__main__':
    main()
