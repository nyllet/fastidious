"""A dict literal whose keys are not all of one type

`mixed_value_types_in_a_dict.py` is the same question asked of the values. Both are
needed, because a dict carries two types and a rule written for one of them says
nothing about the other: `fastidious::dict<K, V>` has to be given a K and a V, and
there is no spelling for a key that is sometimes a str and sometimes an int.

python calls this `dict[str | int, int]` and is content with it. **mypy is clean here
and pylint scores it 10.00/10**, so this is fastidious's own call, resting on the
generated c++ rather than on a linter.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Build one and read it back"""
    mixed = {'alpha': 1, 2: 3}
    print(mixed['alpha'])


if __name__ == '__main__':
    main()
