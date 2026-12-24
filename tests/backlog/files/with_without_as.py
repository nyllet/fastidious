"""A with statement that does not name what it opened

NOT SUPPORTED YET. fastidious rejects this while parsing:

    syntax error, unexpected COLON, expecting AS

**Valid python, and mypy --strict and pylint are both content with it.** It is the
natural form whenever the manager is only there for its effect - a lock, a timer, a
directory change - and nothing in the block needs to name it.

The grammar rule is `WITH expression AS NAME COLON ...`, so the `as` is required. What
it needs is a second alternative without one, and a generated name for the object -
c++ still has to call the variable something, even when nothing refers to it, or the
temporary would be destroyed at the end of the full expression rather than at the end
of the block. That name must not collide with anything the block declares.

The same gap applies to `with open(...)` with no `as`, which is rarer but just as legal.
"""


class Announcer:
    """Say when the block starts and ends"""

    def __init__(self, name: str) -> None:
        """Remember what this announcer is called"""
        self.name = name

    def __enter__(self) -> Announcer:
        """Announce the start of the block"""
        print('entered ' + self.name)
        return self

    def __exit__(self, _kind: object, _value: object, _trace: object) -> None:
        """Announce the end of the block"""
        print('left ' + self.name)


def main() -> None:
    """Run a block whose manager is never named"""
    with Announcer('the block'):
        print('inside')


if __name__ == '__main__':
    main()
