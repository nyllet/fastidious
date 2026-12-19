"""Functions, nested functions and lambdas returned as a Callable

A returned Callable is a std::copyable_function, which owns what it holds, and what a
returned function uses of the function around it is copied in, since it outlives that
function. One is called where it comes back, kept in a name, or passed on to a Callable
parameter. linux only, until libc++ has std::copyable_function.
"""

from collections.abc import Callable


def adder(step: int) -> Callable[[int], int]:
    """A function adding the step"""
    return lambda value: value + step


def greeter(greeting: str) -> Callable[[str], str]:
    """A function greeting a name"""

    def greet(name: str) -> str:
        return greeting + ", " + name

    return greet


def twice(value: int) -> int:
    """Double a number"""
    return value * 2


def doubler() -> Callable[[int], int]:
    """A module level function, returned"""
    return twice


def apply(function: Callable[[int], int], value: int) -> int:
    """Call the function with the value"""
    return function(value)


def main() -> None:
    """Call returned functions in every way there is"""
    print(adder(2)(5))
    hello = greeter("hello")
    print(hello("ann"), hello("bo"))
    print(apply(adder(10), 1), apply(doubler(), 4))


if __name__ == '__main__':
    main()
