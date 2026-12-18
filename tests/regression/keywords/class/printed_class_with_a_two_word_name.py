"""A class whose name is two words, printed through its __str__

The object an operator<< is handed is named after its class in snake_case, so a
`BigDog` is written to the stream as `big_dog` - a name the module has no other use for.
"""


class BigDog:
    """A dog with a name"""

    def __init__(self, name: str) -> None:
        """Name it"""
        self.name = name

    def __str__(self) -> str:
        """Its name, and that it is big"""
        return "big " + self.name


def main() -> None:
    """Print one"""
    print(BigDog("rex"))


if __name__ == '__main__':
    main()
