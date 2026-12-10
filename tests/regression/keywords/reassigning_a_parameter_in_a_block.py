"""Giving a parameter a new value inside a branch or a loop

python has one name for the parameter throughout the function, so `count = fallback`
in a branch changes the same `count` the return reads. The generated c++ says the same:

    if (count == 0) {
       count = fallback;
    }
    return count;

Declaring a second `count` inside the branch would hide the parameter, and the return
would read the parameter's old value - which -Werror=shadow refuses to compile. A local
declared outside the block was always reassigned this way, and a parameter is now no
different.

tests/regression/keywords/reassigning_a_parameter.py is the same at the top of the
body. A str, container or instance parameter is refused in a block exactly as it is
there.
"""


def or_default(count: int, fallback: int) -> int:
    """Answer the fallback where no count was given"""
    if count == 0:
        count = fallback
    return count


def countdown(start: int) -> None:
    """Count down to zero, and say where the count ended"""
    while start != 0:
        print(start)
        start = start - 1
    print(start)


def main() -> None:
    """Default, count down, and show the caller's value untouched"""
    print(or_default(0, 3))
    print(or_default(5, 3))
    value = 3
    countdown(value)
    print(value)


if __name__ == '__main__':
    main()
