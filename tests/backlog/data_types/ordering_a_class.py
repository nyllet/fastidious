"""A class that says how two of its objects compare

python sorts a list of objects by asking `__lt__`, and c++ sorts by `operator<`, so the
two line up exactly - `std::ranges::sort` would take a class that has one. Until then
`sorted()` over a list of instances is refused,
tests/negative/builtin_functions/sorted_or_set_over_a_class.py.

**Two things are missing, and the first is the larger.** `<`, `>`, `<=` and `>=` are in
neither the lexer nor the grammar, so the body below cannot be written at all today -
this file stops at the `<` rather than at the sort. The second is `__lt__`, which
appears nowhere in the source: like every other dunder it would reach c++ under its own
name, which [lex.name]/3 reserves, so it wants mapping to `operator<` the way `__del__`
is mapped to the destructor.

**The ordering operators are worth far more than sorting.** Nothing in fastidious can
ask whether one number is smaller than another, which is why several tests compare with
`==` where they would rather not.

python runs this program and prints `fido` and then `rex`.
"""


class Dog:
    """A dog with a name"""

    def __init__(self, name: str) -> None:
        self.name = name

    def __lt__(self, other: Dog) -> bool:
        """Say which of two dogs comes first"""
        return self.name < other.name


def main() -> None:
    """Sort a list of them"""
    kennel: list[Dog] = [Dog('rex'), Dog('fido')]
    for dog in sorted(kennel):
        print(dog.name)


if __name__ == '__main__':
    main()
