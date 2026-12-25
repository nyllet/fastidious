"""An optional attribute checked with 'is not None', then used as what it holds

A check proves an attribute holds a value just as it proves a name does, from
outside the class and through self: in the branch where it holds, after a return
where it does not, and in the else of 'is None'. The c++ asks has_value() and reads
value(), which throws if something has taken the value away in between - where python
raises TypeError - rather than reading what is not there.
"""
import sys


class Position:
    """The square a pawn last skipped over, if any"""

    def __init__(self) -> None:
        """Nothing skipped yet"""
        self.skipped: int | None = None

    def advance(self, at: int) -> None:
        """Move a pawn two squares, skipping one"""
        self.skipped = at + 1

    def capture_square(self) -> int:
        """Where a pawn takes en passant, or -1"""
        if self.skipped is None:
            return -1
        return self.skipped * 10

    def describe(self) -> None:
        """Say what was skipped"""
        if self.skipped is None:
            print('nothing skipped')
        else:
            print('skipped', self.skipped)


def main() -> None:
    """Check before and after a pawn moves"""
    position = Position()
    print(position.capture_square())
    position.describe()
    position.advance(len(sys.argv))
    if position.skipped is not None:
        print(position.skipped + 1)
    print(position.capture_square())
    position.describe()


if __name__ == '__main__':
    main()
