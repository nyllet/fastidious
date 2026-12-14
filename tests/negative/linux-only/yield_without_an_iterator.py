"""Verify that a function that yields is declared to

mypy asks for a Generator or one of its supertypes; fastidious understands Iterator.

The expected diagnostic is checked in beside this file.
"""
def numbers() -> None:
    """Some numbers"""
    yield 1


def main() -> None:
    """Walk the generator"""
    for value in numbers():
        print(value)


if __name__ == '__main__':
    main()
