"""startswith given several prefixes at once

NOT SUPPORTED YET. fastidious rejects this with

    startswith() takes one prefix here, not a tuple of them. That is not implemented
    yet - it would be an || chain of the separate tests. Write it that way for now

`s.startswith(prefix)` maps exactly onto `s.starts_with(prefix)`, which is why the
one-prefix form works. python's other two forms do not map onto that member and are
refused rather than quietly answered wrongly. Both are buildable during
lowering, which is what makes this a backlog entry rather than a rule:

    s.startswith(('un', 're'))   an || chain of one starts_with per element, for a
                                 tuple written out as a literal. A tuple held in a
                                 variable would need a loop or a fold instead
    s.startswith('un', 2)        looking between a start and an end, which wants a
                                 substr or a compare(pos, n, prefix) == 0

`endswith` has exactly the same two shapes and wants the same two rewrites.

A prefix that is not a str at all is a different matter and stays refused for good -
python raises TypeError for it too. See
tests/negative/datatypes/startswith_a_number.py.
"""


def is_negated(word: str) -> str:
    """Say whether a word carries one of the negating prefixes"""
    if word.startswith(('un', 'in', 'non')):
        return word + ' is negated'
    return word + ' is not negated'


def main() -> None:
    """Try a few words"""
    print(is_negated('undoing'))
    print(is_negated('incapable'))
    print(is_negated('running'))


if __name__ == '__main__':
    main()
