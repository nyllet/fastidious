"""A context manager built with no with anywhere, which runs its block regardless

A class with `__enter__` and `__exit__` lowers to a constructor and a destructor, and
c++ runs both whether or not the object was built in a `with` header. python runs
neither: `__enter__` is called by the `with` statement and by nothing else. Measured:

    python      inside the block
    generated   entered the block
                inside the block
                left the block

**Two lines python never prints**, from a program that is accepted, compiles and runs -
the silent wrong answer this project ranks worst. mypy --strict is clean and pylint
scores it 10.00/10, so it is fastidious's own call.

The rule that already exists is next door: a manager named before the `with` is refused,
because `__init__` and `__enter__` would then run at two different moments where c++ has
one. Building one with **no** `with` at all is the same mistake with nothing to refuse
it - and the same question answers both, which is whether the object escapes the
statement that built it.

The accepting side is tests/regression/keywords/custom_context_manager.py, and the
refusal next door is tests/backlog/keywords/with_an_existing_manager.py, which is a
backlog entry rather than a negative test because that shape is meant to work one day.
"""


class Guard:
    """Announce the block it guards"""

    def __init__(self, name: str) -> None:
        """Remember what this guard is called"""
        self.name = name

    def __enter__(self) -> Guard:
        """Announce the start of the block"""
        print('entered ' + self.name)
        return self

    def __exit__(self, kind: object, value: object, trace: object) -> None:
        """Announce the end of the block"""
        print('left ' + self.name)


def main() -> None:
    """Build a guard and never enter it"""
    guard = Guard('the block')
    print('inside ' + guard.name)


if __name__ == '__main__':
    main()
