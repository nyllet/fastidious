"""Verify that a nonlocal python refuses is refused, in python's words

Each of these is a SyntaxError in python: naming a parameter, a name no function around
binds, or one the function has already used or assigned before the declaration.

The expected diagnostic is checked in beside this file.
"""

LIMIT = 3


def parameter(count: int) -> int:
    """Declare a parameter nonlocal"""

    def raised(value: int) -> int:
        nonlocal value
        return value + 1

    return raised(count)


def unbound(count: int) -> int:
    """Declare a name nothing around binds"""

    def assigned() -> int:
        nonlocal missing
        missing = 1
        return missing

    return assigned() + count


def module_level(count: int) -> int:
    """Declare a module constant nonlocal"""

    def limited() -> int:
        nonlocal LIMIT
        return LIMIT

    return limited() + count


def used_first(count: int) -> int:
    """Read a name before declaring it"""

    def changed() -> int:
        print(count)
        nonlocal count
        count = 2
        return count

    return changed()


def assigned_first(count: int) -> int:
    """Assign a name before declaring it"""

    def changed() -> int:
        total = 2
        nonlocal total
        return total

    total = count
    return changed()


def main() -> None:
    """Call each"""
    print(parameter(1), unbound(1), module_level(1), used_first(1), assigned_first(1))


if __name__ == '__main__':
    main()
