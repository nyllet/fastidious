"""A program that binds the name the generated main wants for its arguments

main reads `sys.argv` through a vector built at the top of its body, and that vector
needs a name - which the program may already be using. Here it uses two of them, so
the name has to be given way to twice: once for the local and once for the loop
variable a block inside main binds, which would shadow the vector rather than
redeclare it, and shadowing is an error in a project built with `-Wshadow`.

**Printing cannot see any of this.** Whatever the vector ends up called, the output is
the same; what a clash produces is a generated project that does not compile, so this
test fails by failing to build rather than by printing something else.
"""

import sys


def main() -> None:
    """Bind the name twice over, and read sys.argv beside it"""
    arguments = "mine"
    print(arguments)
    for arguments_ in [1, 2]:
        print(arguments_)
    if len(sys.argv) == 1:
        print("no arguments were given")


if __name__ == '__main__':
    main()
