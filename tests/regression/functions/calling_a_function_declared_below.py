"""A function is callable from above where it is declared

python looks a name up when the line runs, so a module that declares main() first and
its helpers after is ordinary, and both linters are content with it. c++ reads a source
top to bottom, so the generated file declares every function the module has before it
defines any of them - which is what makes the order the author chose stop mattering.

The declaration is written whether or not anything calls the function from above, since
an uncalled one costs nothing and working out which calls need it could be wrong.

**What this catches**: with the declarations gone the generated project does not build,
'announce' not having been declared at the point main calls it.
"""


def main() -> None:
    """call a function declared further down"""
    announce(3)


def announce(number: int) -> None:
    """print the number"""
    print(number)


if __name__ == '__main__':
    main()
