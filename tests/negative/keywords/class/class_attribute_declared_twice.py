"""A class attribute written twice in the same class body

A class attribute becomes a declaration in the generated c++, and c++ allows one
declaration per name - so the second one is `redeclaration of 'Circle::label'` and the
program does not build. python keeps the last value and says nothing.

`tests/negative/naming/module_level_name_declared_twice.py` is the same rule in the
other place it applies: a class body and module level become declarations in the
generated c++, where one per name is all there is.

**python is content with this**, mypy is clean and pylint scores it 10.00/10, so the
rule is fastidious's own and rests on what the class body becomes.

The expected diagnostic is checked in beside this file.
"""


class Circle:
    """A circle with a label"""

    label = "round"
    label = "square"


def main() -> None:
    """Read it"""
    print(Circle.label)


if __name__ == '__main__':
    main()
