"""A comparison of a constant '&' or '|' with a number

Both sides are known while transpiling, and gcc reads the bits of a constant `|` or
`&` well enough to see that `(x | 711) != 3` can never be false, which it reports as a
comparison that always answers the same - about the c++, where python only answers.
So the answer is what is written, as it is for a comparison of a wide constant with a
narrow one in wide_constant_comparison.py.

The declaration is the subject here rather than the printing, so the generated c++ is
pinned beside this file.
"""

EITHER = 2120448 * 17 | 79 * 9 != 3
BOTH = 16586 * 97 & 0 != 7
SAME = 12 | 3 == 15


def said(answer: bool) -> str:
    """The answer in words, the same in both languages"""
    if answer:
        return "true"
    return "false"


def main() -> None:
    """Print each answer"""
    print(said(EITHER), said(BOTH), said(SAME))


if __name__ == '__main__':
    main()
