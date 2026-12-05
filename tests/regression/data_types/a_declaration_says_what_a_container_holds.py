"""A declaration says what a container holds, where its elements do not

`values: list[float] = [1, 2]` is a list of float to python and to mypy, which read the
literal from the annotation - and a `std::vector<int>` is not a `std::vector<double>`,
so a type taken from the elements alone would not stand where the declaration asked:

    values: list[float] = [1, 2]
    std::vector<int>{1, 2}   conversion from 'vector<int>' to non-scalar type 'vector<double>'

**Every literal here is written out as whole numbers, and that is not arbitrary.** Put a
2.5 among them and the elements answer float by themselves, so the declaration has
nothing left to say and the line could not fail.

Three places say what a container holds, and each is asked separately: an assignment, a
return, and an argument standing where a parameter was declared. A list, a set and a
dict each spell a type of their own, and the last line is a list of lists, where what
was declared has to reach the literal nested inside it.

python, mypy --strict and pylint accept every line, so what this catches is accepted
python generating c++ that will not compile.
"""


def takes(rates: list[float]) -> None:
    """Read a list of float an argument supplied as whole numbers."""
    print(rates)


def made() -> list[float]:
    """Answer a list of float written out as whole numbers."""
    return [1, 2]


def main() -> None:
    """Write a whole number wherever a float was declared."""
    values: list[float] = [1, 2]
    print(values)
    print(made())
    takes([3, 4])
    seen: set[float] = {5, 6}
    print(sorted(seen))
    rates: dict[str, float] = {"a": 7}
    print(rates)
    grid: list[list[float]] = [[8, 9]]
    print(grid)


if __name__ == '__main__':
    main()
