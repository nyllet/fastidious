"""A container that holds an optional, printed whole

python writes `[1, None]` for a list holding an absent value. fastidious refuses it,
in every shape a container can hold an optional: directly, nested inside another list,
as a dict's value, and through an f-string placeholder.

**The argument is the one that refuses `print(None)` itself.** A c++ program writing
`None` is claiming to have something, and unlike a single optional there is no check
that could speak for every element at once - so the honest answer is the loop, which
`tests/regression/data_types/walking_a_list_of_optionals.py` is.

**python accepts all four and pylint scores them 10.00/10**, mypy included, so this is
fastidious's own call rather than the linters'. What it buys is that
`fastidious::to_string` has no overload for an optional at all: there is no road by
which an absent value reaches a program's output unexamined.

The expected diagnostics are checked in beside this file.
"""

import sys


def lookup(wanted: int) -> int | None:
    """Answer the number when it is the one we know, and None when it is not"""
    if wanted == 1:
        return wanted
    return None


def main() -> None:
    """Print four containers that each hold an optional somewhere"""
    found = lookup(len(sys.argv))
    values: list[int | None] = [found]
    nested: list[list[int | None]] = [values]
    scores: dict[str, int | None] = {"a": found}
    print(values)
    print(nested)
    print(scores)
    print(f"{values}")


if __name__ == '__main__':
    main()
