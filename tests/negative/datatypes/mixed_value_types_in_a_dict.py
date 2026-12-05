"""A dict literal whose values are not all of one type

`mixed_key_types_in_a_dict.py` is the same question asked of the keys.

Nothing here says what the dict is to hold, so what it holds is whatever the entries
make it - a str and an int. Taking the type from the **first entry** and applying it to
the rest would accept this and leave the generated c++ to fail with `no matching
function for call to fastidious::dict<std::string, std::string>` - loud, but pointing at
the wrong language and naming none of the real problem.

Saying outright that a value is one of two types is a different program, and
`tests/backlog/data_types/union_of_two_types.py` is what that one waits for. python
reads this one as `dict[str, object]`, which is **open** - a float put in afterwards is
clean to mypy - where what is written out is closed.

**python and pylint accept this file**, and mypy infers `dict[str, object]` without
complaint, so this is fastidious's own call, resting on the generated c++ rather than on
a linter.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Build a dict whose values are of two different types"""
    person = {"name": "Alice", "age": 25}
    print(person)


if __name__ == '__main__':
    main()
