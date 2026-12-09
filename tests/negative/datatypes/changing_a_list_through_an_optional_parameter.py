"""A function that changes the list an optional parameter holds

python hands `drain` the caller's own list, so the caller's `numbers` is empty after
the call - and `None` where there is no list at all. c++ has no reference to a
`std::optional` that binds to both: a `std::vector` passed as one is a converted
copy, which a non-const reference will not take and whose emptying the caller would
not see, and `std::nullopt` is a temporary as well. So it is refused:

    'drain' changes what 'items' holds, and changing a container through a parameter
    that may be None is not supported yet: check for None before the call and declare
    the parameter as a 'list'

A pointer would say it - `std::vector<int>*`, with `nullptr` for None - and is what
tests/backlog/functions/changing_a_list_through_an_optional_parameter.py waits for.
"""


def drain(items: list[int] | None) -> None:
    """Print and remove every item, last first"""
    while items:
        print(items.pop())


def main() -> None:
    """Drain a list, then nothing"""
    numbers = [1, 2, 3]
    drain(numbers)
    print(numbers)
    drain(None)


if __name__ == '__main__':
    main()
