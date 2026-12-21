"""zip() where its c++ cannot stand in for it

std::views::zip hands over a tuple of references into the lists it walks, where
python's zip() answers tuples of their own. So it is understood only as what a for
walks, into a name per list, and only of lists: a str is walked as chars in c++.
zip() of a single list is refused too, which python walks as tuples of one.

The expected diagnostics are checked in beside this file.
"""


def main() -> None:
    """Misuse zip"""
    names = ["ann", "bob"]
    counts = [1, 2]
    pairs = zip(names, counts)
    for pair in pairs:
        print(pair)
    for pair in zip(names, counts):
        print(pair)
    for name in zip(names):
        print(name)
    for letter, count in zip("ab", counts):
        print(letter, count)


if __name__ == '__main__':
    main()
