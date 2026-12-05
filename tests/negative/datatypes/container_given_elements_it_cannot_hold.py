"""A container declared to hold one kind and given another

`set[int]` becomes a `std::unordered_set<int>`, and a set of str becomes a
`std::unordered_set<std::string>`. One does not convert to the other, so this is
accepted python producing c++ that cannot compile. mypy refuses every line here while
reading, so it is the floor rather than fastidious being stricter.

**Only kinds that cannot overlap are refused.** `values: list[float] = [1, 2]` is
ordinary python and clean to mypy - an int literal standing for a float - so it is
accepted, and a rule that compared the parameters exactly would refuse it. A tuple is
checked more closely by a rule of its own, which can afford to be: its width is part of
its type and every element is known.

All three are reported at once, sharing a pass.
"""


def main() -> None:
    """Declare three containers and fill each with the wrong thing"""
    letters: set[int] = {"a", "b"}
    numbers: list[int] = ["alpha"]
    ages: dict[str, int] = {"zebra": "five"}
    print(len(letters))
    print(len(numbers))
    print(len(ages))


if __name__ == '__main__':
    main()
