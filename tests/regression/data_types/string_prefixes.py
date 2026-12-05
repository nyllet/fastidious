"""startswith and endswith

c++ asks the same two questions and spells them with an underscore, so the mapping is
exact: `word.startswith('un')` becomes `word.starts_with("un")`, no helper and no
wrapping. **A matching name is not the bar on its own** - `find` has one too and
answers npos where python answers -1, so it is refused rather than passed through.

**Only the one-prefix form is this member.** python also takes a tuple of prefixes, and
a start and an end to look between; c++ has no member for either, so both are refused
until lowering builds them - `tests/backlog/data_types/startswith_a_tuple_of_prefixes.py`
says what each would become. A prefix that is not a str is a different question and is
refused for good, in `tests/negative/datatypes/`.

This test asks its questions of ordinary strings rather than of lines read from a file.
`endswith` on an unstripped line is the one place the newline difference is directly
visible: python's line still ends in a newline, so `line.endswith('x')` is False there
and True here. `tests/extensions/file_lines_lose_the_newline.py` documents that, and
keeping it out of this file keeps this one a regression test.
"""

import sys


def describe(word: str) -> str:
    """Say what a word begins and ends with"""
    answer = word
    if word.startswith('un'):
        answer = answer + ' begins with un'
    if word.endswith('ing'):
        answer = answer + ' and ends with ing'
    return answer


def main() -> None:
    """Describe a few words, and one the command line decides"""
    print(describe('undoing'))
    print(describe('unhappy'))
    print(describe('running'))
    print(describe('plain'))
    if len(sys.argv) == 99:  # never true, but not foldable either
        print(describe('unending'))


if __name__ == '__main__':
    main()
