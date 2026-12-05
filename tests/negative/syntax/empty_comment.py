"""A '#' on a line of its own with nothing after it

A comment is a statement in fastidious, carried into the generated c++, so a `#` with
no text is a statement that says nothing - the stray left behind when the line that
followed it was deleted.

The same character is a paragraph break when it stands inside a block of comments, and
that is accepted: `tests/deviations/comment_paragraph_break.py` is the file for it. The
line above is the whole difference between the two, which is why this one is written
with a statement above it rather than a comment.

**python and pylint are both content** - a `#` is a comment whatever it holds, and
pylint scores this file 10.00/10 - so this is fastidious's own call, and it rests on
what a comment means here rather than on a linter.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Print two numbers with a stray hash between them"""
    print(1)
    #
    print(2)


if __name__ == '__main__':
    main()
