"""An optional declared to hold one kind and given another

`second: int | None = first`, where `first` is declared `str | None`, generates
`std::optional<int> second = first;` - and a `std::optional<std::string>` does not
convert to one. python runs it, an annotation binding nothing while the program runs,
and **mypy reports it**, so this is the floor rather than fastidious being strict.

It is the rule that refuses a container given elements it cannot hold, one shape
further along: an optional holds a single value rather than a run of them, so what is
wrong is the whole assignment, and the message is the one every other mismatched
assignment takes.

**What this catches**: give `second` the same kind as `first` and the file is accepted,
so the kinds are the whole of what is wrong with it.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Declare an optional of one kind and give it another"""
    first: str | None = None
    second: int | None = first
    if second is None:
        print("nothing")


if __name__ == '__main__':
    main()
