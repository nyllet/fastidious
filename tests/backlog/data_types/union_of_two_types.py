"""A value declared to be one of two types

`str | int` is a union of two real types, which c++ spells `std::variant`. Only
`X | None` parses, that one being an optional, so this file stops at the annotation.

**It is not the mixed literal one step along.** `{"name": "Alice", "age": 25}` written
without an annotation is `dict[str, object]` to python, which is **open** - a `1.5` put
in afterwards is clean to mypy - where a variant is closed and refuses it. Written out
as a union the two agree: mypy refuses the float as well, which is what makes this the
spelling a variant may be built from.
`tests/negative/datatypes/mixed_value_types_in_a_dict.py` is the other case.

**What may be done with one is python's own line rather than a restriction fastidious
would be adding.** mypy accepts printing the dict and printing a value out of it, and
refuses `person["age"] + 1` as *Unsupported operand types for + ("object" and "int")*
and `len(person["name"])` for an incompatible *"object"*. A `std::visit` draws the line
in the same place.

What it waits for, in order: the grammar taking `A | B` where it takes `X | None`; a
variant type carrying its alternatives in a **canonical order**, since `str | int` and
`int | str` are one type to python and would otherwise be two in c++; a visit in
`format.hpp`; and a rule that a variant may only be printed.

The c++ itself is not the hard part - a `fastidious::dict` of
`std::variant<std::string, int>` builds under `-Wall -Wextra -Werror` and prints what
python prints, byte for byte. The last item is the cost worth knowing: an optional is
print-until-proven, `is not None` being what proves it, where narrowing a variant needs
`isinstance`, which fastidious has no form of - so a variant is print-only until that
exists.
"""


def main() -> None:
    """Build a dict of two declared kinds and print what is in it"""
    person: dict[str, str | int] = {"name": "Alice", "age": 25}
    print(person)
    print(person["age"])


if __name__ == '__main__':
    main()
