"""Iterating a dict by key and looking each value up again

`for key in person:` followed by `person[key]` asks the dict for something it was
already walking. **pylint says the same**: `C0206: Consider iterating with .items()
(consider-using-dict-items)`, which takes this file from 10.00 to 8.75.

The dict deliberately has **one value type**. A mixed one - `{"name": "Alice", "age":
25}` - is `dict[str, object]` in python, has no c++ equivalent, and is refused for that
instead (see mixed_value_types_in_a_dict.py), which would leave this file passing for a
reason other than the one it is named after.

**The recommended form works**: `for key, value in d.items():` becomes
`for (const auto& [key, value] : d.entries())`, a structured binding over the dict's
entries. tests/regression/data_types/dict_items.py covers it, so the advice the message
gives is advice fastidious will accept.
"""


def looping_through_a_dictionary() -> None:
    """Iterate a dict by key and look each value up again"""
    ages = {"alice": 25, "bob": 31, "carol": 42}
    for key in ages:
        print(key)
        print(ages[key])


def main() -> None:
    """call relevant functions"""
    looping_through_a_dictionary()


if __name__ == '__main__':
    main()
