"""A nested function handed back to the caller

The lambda a nested function becomes captures by reference, which is right only while
the function around it is still running. One that is returned outlives it, so it has to
capture by copy instead - and python's late reading of a name then has nothing left to
change it, which makes the two agree.

The returned type is a 'Callable', which fastidious does not support yet either, nor
using a function as a value; tests/negative/functions/nested_function_used_as_a_value.py
is that refusal.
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
