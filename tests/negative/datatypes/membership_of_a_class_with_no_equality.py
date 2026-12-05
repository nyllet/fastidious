"""`in` asked of a list holding a class that says nothing about equality

python's `in` compares with `==`, which falls back to **identity** until a class says
otherwise - so `dog in kennel` asks whether that very object is one of the elements.
A container here holds values and copies what it is given, measured in the generated
c++:

    std::vector<Dog> kennel = std::vector<Dog>{rex, Dog("fido")};

so the object `rex` names is not the object in the list, and nothing of its identity
survives to be asked about. **That is why comparing addresses is not the answer**: a
`find_if` over `&one == &rex` was written by hand and run, and it says `not found`
where python says `found`, which is a silent wrong answer rather than a translation.

    Dog('rex') in kennel    python not found   and by address, not found - agreeing
    rex in kennel           python found       and by address, NOT found - disagreeing

Today the program is refused; before that it reached the c++ compiler as
`no match for call to (const std::ranges::__contains_fn)`, a class having no
`operator==`.

**python runs this, `mypy --strict` is clean and pylint scores it 10.00/10**, so the
refusal is fastidious's own, argued on the object model: a list of values cannot answer
a question about identity.

A class that declares `__eq__` is asking about values instead, and that one has an
answer waiting for it - tests/backlog/data_types/membership_through_equality.py.

Both `in` and `not in` are below, one message between them: the message describes the
question, and python says 'in' for both - `3 not in "alpha"` raises
`TypeError: 'in <string>' requires string as left operand`.

The expected diagnostics are checked in beside this file.
"""


class Dog:
    """A dog with a name"""

    def __init__(self, name: str) -> None:
        self.name = name


def main() -> None:
    """Ask both ways round"""
    rex = Dog('rex')
    kennel: list[Dog] = [rex, Dog('fido')]
    if rex in kennel:
        print('found')
    if Dog('spot') not in kennel:
        print('no spot')


if __name__ == '__main__':
    main()
