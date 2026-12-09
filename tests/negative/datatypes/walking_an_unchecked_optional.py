"""Counting and walking an optional nothing has checked

python raises TypeError on `len(None)` and on a loop over None, and mypy refuses each of
these before then. The c++ would not say so for a loop: a `std::optional` is a range of
its own, so a loop over one compiles and walks the optional instead of what it holds.

    'items' may be None, so it cannot be used as a 'list': check it first, as in 'if
    items is not None:'
"""


def walk(items: list[int] | None) -> None:
    """Count, sort and walk an optional without checking it"""
    print(len(items))
    print(sorted(items))
    for item in items:
        print(item)


def main() -> None:
    """Hand over a list, which the function cannot know"""
    walk([3, 1])


if __name__ == '__main__':
    main()
