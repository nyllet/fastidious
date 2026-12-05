"""Printing a dict view

python's `d.keys()` and `d.values()` answer a lazy view, and printing one shows the
view: `dict_keys(['a', 'b'])`. fastidious answers a list, because a list is what c++
has that composes with everything else - `len`, `sorted`, a range-for and `in` all work
on it - so printing one shows a list.

**This is an extension by the mechanical test**: python runs the file and prints
something else, so python cannot supply the expected output and it is checked in.

Nothing here is a reason to print a view directly. `sorted(d.keys())` prints the same
text in both languages and is what `tests/regression/data_types/dict_keys_and_values.py`
asks of them; this file exists only so the difference is written down and noticed if it
changes.
"""


def main() -> None:
    """Print each view directly"""
    scores = {"alpha": 1, "beta": 2}
    print(scores.keys())
    print(scores.values())


if __name__ == '__main__':
    main()
