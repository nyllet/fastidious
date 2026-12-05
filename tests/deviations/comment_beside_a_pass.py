"""A comment standing beside the pass in an otherwise empty block

A comment is not a statement to python: a block holding only one is an
`IndentationError: expected an indented block`, which
`tests/negative/keywords/block_with_only_a_comment.py` is about. The other half of that
same question is here - since a comment does not make a block non-empty, it does not
make the `pass` beside it unnecessary either, and both are accepted.

fastidious reads a comment as a statement everywhere else: it is carried into the
generated c++, indented with the block it belongs to, and may stand between statements.
Only the counting of an empty block ignores it.

**This sits in tests/deviations rather than tests/regression** for the ordinary reason
a file does: the standalone comment makes the token stream differ from CPython's, which
reports `NL` where fastidious reports `NEWLINE`. Everything else about the file is
checked as any regression test is - it lints clean, builds, and prints what python
prints.
"""


def announce(number: int) -> None:
    """Announce every number except two, which is passed over in silence"""
    if number == 2:
        # two is deliberately not announced
        pass
    print(f"looked at {number}")


def main() -> None:
    """Look at a few numbers"""
    announce(1)
    announce(2)
    announce(3)


if __name__ == '__main__':
    main()
