"""An __exit__ whose exception parameters are not marked as ignored

python hands `__exit__` the exception leaving the block, and requires the three
parameters whether or not they are read. fastidious writes `__exit__` as the destructor,
which takes nothing, so the three are never read - and a parameter nothing reads is
named with a leading underscore here, as everywhere else: `_kind`, `_value`, `_trace`.

The expected diagnostics are checked in beside this file.
"""


class Guard:
    """Announce the end of a block"""

    def __init__(self) -> None:
        """Name the block"""
        self.name = "block"

    def __enter__(self) -> Guard:
        """Hand the manager to the block"""
        return self

    def __exit__(self, kind: object, value: object, trace: object) -> None:
        """Announce the end of the block"""
        print("left the " + self.name)


def main() -> None:
    """Leave a block"""
    with Guard() as guard:
        print("inside the " + guard.name)


if __name__ == '__main__':
    main()
