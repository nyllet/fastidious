"""A keyword written hard against what stands beside it

`is`, `in` and `as` are words, so `(count)is one` and `"alpha"not in words` run two words
together and have to be taken apart before they can be read at all. A space on each side
is what keeps them apart, and it costs one character.

**python runs this, and mypy, pyflakes and pylint are all content** - pylint scores it
10.00/10 - so the refusal is fastidious's own. **flake8 reports six of the eight lines**,
as E225 and E275, and says nothing at all about `"alpha"not in words` or `)as handle`,
which are the two that read worst.

The shapes below are both sides of each operator the rule asks about - `is`, `is not`,
`in` and `not in` - and then the `as` of a `with` and the `in` of a `for`. The
parentheses are there to put something against the keyword; dropping them is one way out
of every line, and a space is the other.

Punctuation is a separate question and is not refused: `count==one` reads as two things
whether or not it is spaced, where `"alpha"in` does not.

The expected diagnostics are checked in beside this file.
"""

import sys


def main() -> None:
    """Compare and search with every keyword written against its neighbour"""
    count = len(sys.argv)
    one = 1
    words = ["alpha", "beta"]
    print((count)is one)
    print(count is(one))
    print((count)is not one)
    print(count is not(one))
    print(("alpha")in words)
    print("alpha"not in words)
    where = "/tmp/keyword_with_no_space_beside_it.txt"
    with open(where, "w", encoding="utf-8")as handle:
        handle.write("alpha\n")
    for word in(words):
        print(word)


if __name__ == '__main__':
    main()
