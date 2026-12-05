"""A whole number larger than a c++ long long

fastidious widens a literal from `int` to `long long` where the value needs it, and
`tests/regression/data_types/large_integers.py` is where that happens. `long long` is
where the widening stops: c++ has no integer beyond it, while python's grow as far as
the memory allows.

So this is refused rather than wrapped. Wrapping is what the c library's conversion
does on its own, and it would put a different number in the generated program with
nothing said about it - the kind of difference that only shows up in an answer much
later.

**python is perfectly happy with it**, mypy is clean and pylint scores this 10.00/10,
so the limit is fastidious's own and follows from generating c++ rather than from
anything the linters ask for.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Print a number c++ cannot hold"""
    print(99999999999999999999999)


if __name__ == '__main__':
    main()
