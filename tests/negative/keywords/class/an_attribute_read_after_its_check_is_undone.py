"""An optional attribute read where its check no longer holds

A check that an attribute is not None holds until something gives it a value again:
assigning to it, assigning to it on an earlier turn of a loop, or binding the name it
is reached through to another object. mypy --strict refuses each read below, and so
does fastidious.
"""


class Position:
    """The square a pawn last skipped over, if any"""

    def __init__(self) -> None:
        """Nothing skipped yet"""
        self.skipped: int | None = None

    def forget_then_read(self) -> None:
        """Read what was just taken away"""
        if self.skipped is not None:
            self.skipped = None
            print(self.skipped * 2)

    def read_every_turn(self) -> None:
        """Read on a turn after the one that took it away"""
        if self.skipped is not None:
            for _ in range(2):
                print(self.skipped * 2)
                self.skipped = None


def main() -> None:
    """Check one position, then read another"""
    position = Position()
    if position.skipped is not None:
        position = Position()
        print(position.skipped + 1)
    position.forget_then_read()
    position.read_every_turn()


if __name__ == '__main__':
    main()
