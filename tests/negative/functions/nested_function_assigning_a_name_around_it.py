"""Verify that a nested function does not assign a name of the function around it

python makes an assigned name a local of the function it is assigned in, so a nested
function assigning one has a new local of its own, and adding to one raises
UnboundLocalError. The lambda it becomes would change the outer one instead. 'nonlocal'
is what says the outer one is meant, and it is not supported yet.

The expected diagnostic is checked in beside this file.
"""


def renamed(count: int) -> int:
    """Assign a name the function around already has"""
    total = count

    def doubled(value: int) -> int:
        total = value * 2
        return total

    return doubled(count) + total


def counted(count: int) -> int:
    """Add to a name of the function around"""
    total = count

    def bump(value: int) -> int:
        total += value
        return value

    return bump(count) + total


def main() -> None:
    """Call each"""
    print(renamed(2), counted(2))


if __name__ == '__main__':
    main()
