"""A module reached twice through two different imports

fastidious follows the import graph with a worklist, and keeps a set of the modules it
has already done. **This is the shape that makes the set necessary**: main imports left
and right, and both import shared - so shared is pushed onto the worklist twice and
must only be transpiled once.

    main -> left  -> shared
         -> right -> shared

Without the set the second visit would transpile shared again, overwriting its output
and - worse - inserting its names into a second symbol table.

A true cycle (a imports b, b imports a) reaches the same guard and was verified by hand
when imports landed, but it cannot be a test here: python raises ImportError for the
circular form at runtime, so there would be nothing to compare the output against. A
diamond is ordinary python and exercises the same line.
"""

from left import from_the_left
from right import from_the_right


def main() -> None:
    """Announce from both sides"""
    print(from_the_left("hello"))
    print(from_the_right("hello"))


if __name__ == '__main__':
    main()
