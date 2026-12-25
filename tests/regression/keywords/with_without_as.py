"""A with statement that does not name what it opened

The natural form whenever the manager is only there for its effect - a lock, a
timer, a directory change - and nothing in the block needs to name it. c++ still
has to name the object, or a temporary would be destroyed at the end of its
full expression rather than at the end of the block, so it is named after its
class.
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
