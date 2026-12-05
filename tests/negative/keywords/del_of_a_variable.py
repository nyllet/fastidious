"""A variable cannot be deleted

python's `del x` unbinds the name: the variable stops existing, and using it afterwards
is a NameError. c++ has nothing of the kind - a variable lives until its block ends,
and fastidious uses block scope deliberately. There is nothing to generate.

**python accepts this**, and so do mypy and pylint. This is therefore one of the places
fastidious is deliberately stricter, for the same reason it rejects `global`: the
feature depends on names being created and destroyed at runtime, which is the part of
python fastidious does not translate.

`del d[key]` on a dict **is** supported - see
tests/regression/data_types/dict_membership_and_del.py
"""


def main() -> None:
    """Delete a variable"""
    count: int = 1
    del count
    print("gone")


if __name__ == '__main__':
    main()
