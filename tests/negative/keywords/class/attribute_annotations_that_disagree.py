"""Attribute annotations that disagree, with the value or with each other

mypy --strict refuses each, and fastidious does too, in mypy's words where it can:
a value of another type than the annotation says, a list element of another type,
and a second annotation for an attribute __init__ already declared - which would
give the c++ member a second type.
"""


class Position:
    """A position annotated wrongly"""

    def __init__(self) -> None:
        """Declare"""
        self.count: int = 'none'
        self.squares: list[int] = ['a']
        self.turn = 'w'

    def flip(self) -> None:
        """Annotate the turn again"""
        self.turn: str = 'b'


def main() -> None:
    """Use it"""
    position = Position()
    position.flip()
    print(position.count, position.squares, position.turn)


if __name__ == '__main__':
    main()
