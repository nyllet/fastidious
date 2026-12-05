"""startswith given something that is not a str

**python rejects this too**, with `TypeError: startswith first arg must be str or a
tuple of str, not int`, so this is not a place fastidious is stricter than python - it
is the same rule, reported before the program runs rather than while it runs:

    startswith() needs a str to look for, and this one is a 'int'

The check is in TypeInferenceVisitor rather than in SemanticValidator, since the
argument's type is not known until that pass has run.

A *tuple* of str is legal python and is refused separately, as not implemented yet
rather than as wrong - see tests/backlog/data_types/startswith_a_tuple_of_prefixes.py.
"""


def main() -> None:
    """Look for a number at the start of a word"""
    word = 'undoing'
    print(word.startswith(5))


if __name__ == '__main__':
    main()
