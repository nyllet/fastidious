"""A method called on a container that python has no such method for

An unrecognised name is written out as it stands and reaches the c++ compiler as a
member of a type the author never wrote - *'std::string' has no member named nosuch*.
Refusing it here says what is wrong about the python instead.

**mypy reports all four** as `has no attribute` and pylint as `E1101 no-member`, so this
is the floor, and the message borrows mypy's words.

A name python *does* have is a different mistake and gets a different sentence: it is a
method waiting to be lowered, and `tests/backlog/data_types/splitting_a_str.py` is one
of those. Saying 'yet' about a name no python type has would promise something that is
never coming.

The four shapes are one per container, because the question is asked of each separately
and only running all four shows it is asked of all of them.

The expected diagnostics are checked in beside this file.
"""


def main() -> None:
    """Call a method none of the four containers has"""
    text = "a,b"
    values = [2, 1]
    seen = {1, 2}
    scores = {"a": 1}
    print(text.nosuch())
    print(values.nosuch())
    print(seen.nosuch())
    print(scores.nosuch())


if __name__ == '__main__':
    main()
