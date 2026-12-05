"""`.keys()` is the long way round when iterating or testing membership

`for key in d.keys():` walks exactly the keys that `for key in d:` walks, in the same
order, and `key in d.keys()` asks exactly what `key in d` asks. **pylint refuses both**
as `C0201: Consider iterating the dictionary directly instead of calling .keys()`,
which takes this file from 10.00 to 7.50.

fastidious refuses them for the same reason plus a second one: the direct form is
answered by the dict in O(1) and without building the list of keys, while `.keys()`
copies every key into a vector first.

The membership line is here because the diagnostic advises a line to write, and that
line is the author's own: it carries `not in` where they wrote `not in`.

**`.keys()` itself is supported**, where pylint is content with it: `len(d.keys())`,
`sorted(d.keys())`, and anything else that wants the keys as a list. So is `.values()`
in every position, there being no shorter way to say it. See
tests/regression/data_types/dict_keys_and_values.py.
"""


def main() -> None:
    """Walk a dict the long way round, and ask it about a key the same way"""
    scores: dict[str, int] = {"zebra": 5, "apple": 3}
    for name in scores.keys():
        print(name)
    if "pear" not in scores.keys():
        print("no pear")


if __name__ == '__main__':
    main()
