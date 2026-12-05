"""An empty tuple is not a tuple of one

`t: tuple[int] = ()` declares a tuple holding one int and assigns it a tuple holding
nothing. A tuple has a fixed width, so those are different types - `tuple[()]` and
`tuple[int]` - and no value of one is a value of the other.

**mypy rejects it too**: `Incompatible types in assignment (expression has type
"tuple[()]", variable has type "tuple[int]")`. The python interpreter accepts the
file, annotations being unenforced at runtime.

Without the check the generated c++ fails instead, with `conversion from 'tuple<>' to
non-scalar type` - loud, but pointing at the wrong language. The annotated-assignment
check compares tuple parameters: width first, then the type in each position.

**A tuple is the only container checked that way**: it has a fixed width and a type per
position, and every element of a literal is known.
mypy reads `x: list[float] = [1, 2]` from the annotation rather than from the literal,
which is more than a parameter comparison, so lists are left alone.
"""


def main() -> None:
    """Declare a one element tuple and assign it an empty one"""
    t: tuple[int] = ()
    print(t)


if __name__ == '__main__':
    main()
