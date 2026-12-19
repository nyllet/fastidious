"""Verify that Iterator is imported before it is used

python raises NameError when the annotation is read, and mypy says the name is not
defined.

The expected diagnostic is checked in beside this file.
"""
def numbers() -> Iterator[int]:
    """Some numbers"""
    yield 1


def main() -> None:
    """Walk the generator"""
    for value in numbers():
        print(value)


if __name__ == '__main__':
    main()
