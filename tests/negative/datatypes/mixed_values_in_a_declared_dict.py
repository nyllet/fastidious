"""A dict literal whose entries disagree, where the statement says what it holds

`mixed_value_types_in_a_dict.py` is the same literal with nothing declared, and there
the only thing wrong is that the entries disagree with one another - nothing else has
said what the dict is. Here the author has said it, so what is wrong is the entry that
breaks what they said, which is what mypy reports.

**mypy rejects all three**, naming the entry and the type it expected, so this is the
floor rather than fastidious being strict about it. pylint has no type inference and is
content.

The second one is why the declaration is asked of every entry rather than of the pair
that disagreed: there it is the *first* entry that breaks the declaration, while the
entry disagreeing with it is the one the declaration asked for. Reporting the pair would
name an entry that is exactly right.

The third asks it of a key, the one piece of position a dict really has.

The fourth is a dict inside a dict: what the statement declares describes the outer one,
so the inner is measured against its own entries. Without that the inner would be told
its value is not a dict, which is what the outer was promised and not what the inner is.

The expected diagnostics are checked in beside this file.
"""


def main() -> None:
    """Declare three dicts and give each entries that disagree"""
    wanted_str: dict[str, str] = {"name": "Alice", "age": 25}
    wanted_int: dict[str, int] = {"name": "Alice", "age": 25}
    keyed_by_str: dict[str, int] = {"alpha": 1, 7: 2}
    nested: dict[str, dict[str, int]] = {"a": {"b": 1, "c": "x"}}
    print(len(wanted_str))
    print(len(wanted_int))
    print(len(keyed_by_str))
    print(len(nested))


if __name__ == '__main__':
    main()
