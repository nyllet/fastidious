"""Tuples: literals of every width, mixed element types, indexing and printing

A python tuple becomes a **`std::tuple`**, which is the faithful match: both are
fixed-width, ordered, and may hold a different type in every position.

The element types are spelled out rather than left to `std::make_tuple`, which would
deduce `const char*` for a string literal where python has a str.

**`t[0]` becomes `std::get<0>(t)`**, not an index into uniform storage, because the
type of the result depends on which element is asked for. That is also why the index
has to be a whole number written out in full - `t[i]`, `t[-1]` and an index past the
end are each refused with their own message, see
tests/negative/datatypes/tuple_index_*.py. python allows all three: the first two work
and the third raises IndexError while running.

Printing goes through `fastidious::to_string`, since c++ cannot stream a tuple. A
tuple being heterogeneous, it cannot be walked with a range-for either; `std::apply`
unpacks it into a parameter pack and a fold expression visits each element in order.
**A one-element tuple prints with a trailing comma** - `(42,)` - because python writes
it that way, `(42)` being just a number in brackets. The empty tuple is `()`.

`len(t)`, iteration, unpacking, `count`, `index`, `+` and `in` are all still missing -
tests/backlog/data_types/tuples0.py is the full survey.
"""


def describe(pair: tuple[int, str]) -> None:
    """Take a tuple as a parameter and pick it apart"""
    print(pair)
    print(pair[0])
    print(pair[1])


def main() -> None:
    """Build tuples of a few shapes"""
    empty = ()
    print(empty)

    single: tuple[int] = (42,)
    print(single)
    print(single[0])

    numbers: tuple[int, int, int] = (1, 2, 3)
    print(numbers)
    print(numbers[2])

    mixed: tuple[int, str, float] = (7, "seven", 7.5)
    print(mixed)
    print(mixed[1])

    describe((1, "one"))


if __name__ == '__main__':
    main()
