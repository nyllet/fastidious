"""Verify that the pass statement is handled properly

pass is the block that does nothing, so the only place it can stand is a block of
its own. It becomes an empty statement in c++.
"""


def announce(number: int) -> None:
    """Announce every number except two, which is passed over in silence"""
    if number == 2:
        pass
    print(f"looked at {number}")


def main() -> None:
    """look at a few numbers"""
    announce(1)
    announce(2)
    announce(3)


if __name__ == '__main__':
    main()
