"""A class that says when two of its objects are equal, asked with `in`

python's `in` compares with `==`, so a class declaring `__eq__` turns the question from
identity into one about values - and that one c++ answers exactly, `std::ranges::contains`
comparing with `operator==`. Where no `__eq__` is written the question is about identity
and has no answer here at all, which is refused for good:
tests/negative/datatypes/membership_of_a_class_with_no_equality.py.

**What it waits for is `__eq__` becoming `operator==`.** Today the method reaches the
generated header under its own name - `bool __eq__(const Dog& other) const;` - which
[lex.name]/3 reserves, and nothing routes `in` to it. It is the same mapping `__del__`
has to the destructor.

**The `__eq__` below is not the one mypy wants**, and that is a second thing in the way:
mypy asks for `other: object`, since `__eq__` overrides `object.__eq__`, and fastidious
has no `object` type and no `isinstance` to narrow it with. Written as mypy wants it,
the body cannot be expressed here; written as it is here, mypy reports
*Argument 1 of "__eq__" is incompatible with supertype "builtins.object"*.

python runs this program and prints `found`.
"""


class Dog:
    """A dog with a name"""

    def __init__(self, name: str) -> None:
        self.name = name

    def __eq__(self, other: Dog) -> bool:
        """Two dogs are the same dog when they share a name"""
        return self.name == other.name


def main() -> None:
    """Ask whether an equal-looking dog is in the list"""
    kennel: list[Dog] = [Dog('rex'), Dog('fido')]
    if Dog('rex') in kennel:
        print('found')


if __name__ == '__main__':
    main()
