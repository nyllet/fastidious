"""A nested function handed back to the caller

The lambda a nested function becomes captures by reference while the function around it
runs. One that is returned outlives it, so it captures by copy instead, into a
std::copyable_function: linux only, until libc++ has one. A copy agrees with python's
late reading of a name only while nothing changes the name, which is all this one does.
"""

from collections.abc import Callable


def adder(step: int) -> Callable[[int], int]:
    """A function that adds the step to what it is given"""

    def add(value: int) -> int:
        return value + step

    return add


def main() -> None:
    """Keep an adder and call it twice"""
    add_three = adder(3)
    print(add_three(1))
    print(add_three(10))


if __name__ == '__main__':
    main()
