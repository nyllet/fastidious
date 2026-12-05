"""A list or set literal whose elements disagree, where the statement says what it holds

`mixed_element_types_in_a_container.py` is the same pair of literals with nothing
declared, and there the only thing wrong is that the elements disagree with one another
- nothing else has said what the container is. Here the author has said it, so what is
wrong is the element that breaks what they said, which is what mypy reports.

**mypy rejects all four**, naming the element and the type it expected, so this is the
floor rather than fastidious being strict about it. pylint has no type inference and is
content.

The second one is why the declaration is asked of every element rather than of the pair
that disagreed: there it is the *first* element that breaks the declaration, while the
element disagreeing with it is the one the declaration asked for. Reporting the pair
would name an element that is exactly right.

The fourth is a list inside a list: what the statement declares describes the outer one,
so the inner is measured against its own elements. Without that the inner would be told
its element is not a list, which is what the outer was promised and not what the inner
holds.

The expected diagnostics are checked in beside this file.
"""


def main() -> None:
    """Declare four containers and give each elements that disagree"""
    wanted_int: list[int] = [1, "a"]
    wanted_str: list[str] = [1, "a"]
    seen: set[int] = {"b", 2}
    nested: list[list[int]] = [[1, "a"]]
    print(len(wanted_int))
    print(len(wanted_str))
    print(len(seen))
    print(len(nested))


if __name__ == '__main__':
    main()
