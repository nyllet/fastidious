"""__enter__ that answers something other than the object itself

A class with `__enter__` and `__exit__` lowers to a constructor and a destructor, and
the `with` variable **is** the object - built where the block opens, destroyed where it
closes. So there is nowhere for a different object to go: returning one would mean the
name in the `with` header and the object whose destructor ends the block were two
different things, which RAII has no way to spell.

Returning `self`, or returning nothing at all, are the two shapes that mean what the
translation can deliver, and both are accepted - `tests/regression/keywords/custom_context_manager.py`
is written the first way.

**This is fastidious's own call**: python runs it, mypy is clean and pylint scores it
10.00/10. python hands `guard` the string, so the difference would be a silent one -
the block would read a str where the c++ has the object - which is what makes it worth
a refusal rather than a translation that quietly means something else.

The expected diagnostic is checked in beside this file.
"""


class Guard:
    """Announce the start and the end of a block"""

    def __init__(self, name: str) -> None:
        """Remember the name"""
        self.name = name

    def __enter__(self) -> str:
        """Answer the name rather than the guard"""
        return self.name

    def __exit__(self, _kind: object, _value: object, _trace: object) -> None:
        """Announce the end of the block"""
        print('left ' + self.name)


def main() -> None:
    """Use it"""
    with Guard('the block') as guard:
        print(guard)


if __name__ == '__main__':
    main()
