"""A list or set literal whose elements are of different kinds

Nothing here says what the container is to hold, so what it holds is whatever the
elements make it. Without the rule the type is taken from the first element and the
rest fail only in the generated project, as *no matching function for call to
std::vector<int>::vector(...)*, which points at the wrong language.

Saying outright that an element is one of two types is a different program, and
`tests/backlog/data_types/union_of_two_types.py` is what that one waits for. python
reads these as `list[object]` and `set[object]`, which are **open** - anything at all
may join them afterwards - where what is written out is closed.

`mixed_value_types_in_a_dict.py` beside this one is the same rule for the other
container, and the two are one rule asked of different kinds.

**An int beside a float is deliberately not a disagreement.** python widens those to
float and so does the element type, which is what keeps `[3, 1, 0.2]` working - see
`tests/regression/data_types/container_of_mixed_numbers.py`.

**python accepts both of these and prints them**, and mypy and pylint are content, so
this is fastidious's own call on the c++ argument rather than the floor's.

The expected diagnostics are checked in beside this file.
"""


def main() -> None:
    """Build a list and a set whose elements are of different kinds"""
    values = [1, "a"]
    seen = {"b", 2}
    print(values)
    print(seen)


if __name__ == '__main__':
    main()
