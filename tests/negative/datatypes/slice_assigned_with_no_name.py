"""A slice of a value with no name, assigned to

python accepts it, and changes a list nothing reads afterwards: the one words()
built, which is gone at the end of the statement.
"""


def words() -> list[str]:
    """Some words, built where the caller cannot change them"""
    return ['alpha', 'beta']


def main() -> None:
    """Assign to a slice of what no name holds"""
    words()[1:] = ['gamma']


if __name__ == '__main__':
    main()
