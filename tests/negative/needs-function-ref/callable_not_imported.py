"""Verify that a Callable nothing imported is refused

python reads an annotation lazily and fails only when something asks for it; mypy
refuses the name, and so does fastidious, pointing at the import.

The expected diagnostic is checked in beside this file.
"""


def apply(function: Callable[[int], int]) -> int:
    """Call the function with one"""
    return function(1)


def one(value: int) -> int:
    """The value itself"""
    return value


def main() -> None:
    """Apply a function"""
    print(apply(one))


if __name__ == '__main__':
    main()
