"""A tuple appended to a list, which is one element

`places.append((1, "first"))` appends one tuple. `str.startswith` and `str.endswith`
are the methods that read a tuple as any one of several, and the tuple of prefixes
they become an `||` chain of must not be mistaken for an argument of anything else.
"""


def main() -> None:
    """Append two tuples, one written out and one in a name"""
    places: list[tuple[int, str]] = []
    places.append((1, "first"))
    second = (2, "second")
    places.append(second)
    for place in places:
        name = place[1]
        if name.startswith(("fi", "th")):
            print(name, "has a prefix startswith was given")
        else:
            print(name)


if __name__ == '__main__':
    main()
