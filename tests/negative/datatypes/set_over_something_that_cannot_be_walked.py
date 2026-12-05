"""set() and sorted() over a number, which has no elements to collect.

python raises TypeError for both - 'int' object is not iterable - and mypy
reports that no overload matches, so this is the floor rather than fastidious
being strict about it.
"""


def main() -> None:
    """Hand a number to each of them."""
    print(len(set(5)))
    print(sorted(7))


if __name__ == "__main__":
    main()
