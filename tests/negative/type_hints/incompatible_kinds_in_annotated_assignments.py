"""Annotated assignments whose values are of the wrong kind

`x: str = 0` has its own file, incompatible_types_in_assignment.py. This one puts
several kinds through the same rule in one go, because the message is built from
`describe()` in include/builtin_types.hpp - a table of user-facing spellings, where a
wrong entry is a wrong diagnostic in every message that names that kind.

The expected text is checked in beside this file as `.expected-error`, so the wording
is asserted rather than merely reached. See the note above the tests/negative loop in
tools/pre-commit.sh.

**mypy rejects every one of them**, each with its own `assignment` error, so this is
not a place fastidious is stricter than its linters. pylint is content - it is a type
question.

The optional is the interesting shape: an `int | None` is a `std::optional<int>`, and
`describe()` spells it by recursing into what the optional holds. A `str` does not fit
one. Note `None` itself is refused by a message of its own rather than by this rule, so
it is not here - see none_assigned_to_a_variable.py.
"""


def main() -> None:
    """Assign a value of the wrong kind to each annotation"""
    flag: str = True
    number: str = 1.5
    mapping: str = {"a": 1}
    members: str = {1, 2}
    maybe: int | None = "text"
    print(flag)
    print(number)
    print(mapping)
    print(members)
    if maybe is None:
        print('nothing')


if __name__ == '__main__':
    main()
