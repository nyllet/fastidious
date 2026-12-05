"""`.keys()` and `.values()`

Both keep their names in c++ - `fastidious::dict` has a `keys()` and a `values()` - so
nothing is renamed. What fastidious has to supply is the **type**: each returns a list
of the dict's key or value type, and saying so is what makes everything else compose.
`len()` becomes `.size()`, `sorted()` knows what it holds, a range-for walks it, and
`in` picks the right form.

They return a **copy**, where python 3 returns a lazy view. The contents and the order
are the same, which is what a program can observe; the difference is one pass over the
dict per call. A view would need its own type and iterator for very little.

**Two shapes are refused rather than supported**, because pylint refuses them:
`for k in d.keys():` and `k in d.keys()` both draw `C0201 consider-iterating-dictionary`
and both have a direct form that says the same thing - `for k in d:` and `k in d` - which
the dict answers without building the list of keys at all. See
tests/negative/datatypes/iterating_dict_keys.py.

pylint is content with everything else here: `len(d.keys())`, `sorted(d.keys())`,
walking `d.values()` and `x in d.values()` are all 10.00/10, and all work.

Printing a view directly is a deviation and is **not** done here: python writes
`dict_keys(['a'])` where fastidious writes `['a']`, since a view is a list to it. See
tests/extensions/dict_view_printing.py. `sorted(d.keys())` prints the same in both and
is the better thing to write anyway.
"""


def main() -> None:
    """Walk the keys and the values separately"""
    scores: dict[str, int] = {"zebra": 5, "apple": 3, "mango": 9}

    for score in scores.values():
        print(score)

    print(len(scores.keys()))
    print(len(scores.values()))
    print(sorted(scores.keys()))
    print(sorted(scores.values()))

    if 9 in scores.values():
        print("9 is a value")

    empty: dict[str, int] = {}
    print(len(empty.keys()))


if __name__ == '__main__':
    main()
