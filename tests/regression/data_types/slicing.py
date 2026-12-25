"""A slice of a list

python's slice copies, so the c++ copies too: the elements a view picks out are
gathered into a new vector.
"""


def main() -> None:
    """Print everything but the first element"""
    words = ["alpha", "beta", "gamma"]
    print(words[1:])


if __name__ == '__main__':
    main()
