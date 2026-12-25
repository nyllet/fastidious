"""A dict held by an object, printed whole

A dict is printed by its own to_string, which lives beside the dict rather than with
the other containers' printing. A dict that is a local brings it along with its
declaration; one that is an attribute is declared in its class's header, so the code
that prints it includes the dict itself - from outside the class and from a method.
"""
import sys


class Tally:
    """How many times each piece was moved"""

    def __init__(self, moves: int) -> None:
        """Count the moves of a king and a queen"""
        self.counts = {'king': moves, 'queen': moves + 1}

    def show(self) -> None:
        """Print the counts from within"""
        print(self.counts)


def main() -> None:
    """Print a tally from outside and from within"""
    tally = Tally(len(sys.argv))
    print(tally.counts)
    tally.show()


if __name__ == '__main__':
    main()
