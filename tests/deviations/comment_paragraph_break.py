"""A comment block whose paragraphs are separated by a bare '#'

fastidious carries comments into the generated c++ and requires them to be indented
like the code they stand in, so a comment is a statement here. A bare `#` inside a
block of them is the paragraph break every licence header in the world is written
with, and it reaches the output as a bare `//`, which is what a c++ reader expects to
find there.

A `#` standing on its own, with no comment above it, is a different thing - the stray
left behind by deleting a line - and `tests/negative/syntax/empty_comment.py` is that
refusal. The two are told apart by the line above, which is why this file keeps a
block in a function body and another at module level: the question is asked wherever a
comment is a statement, and the answer has to be the same in both.

**The deviation is the comment, not the paragraph break.** A comment-only line ends in
NEWLINE here where CPython's tokenizer says NL, because CPython throws comments away
and fastidious does not. Every file holding a standalone comment deviates that way;
`standalone_comment.py` is the file that documents it.
"""

# the module level block, which is where a licence header would stand
#
# the bare line above separates two paragraphs of it


def counted(limit: int) -> int:
    """Count up to the limit"""
    total = 0
    for _step in range(limit):
        # the first paragraph of a comment inside a function
        #
        # and the second, after a break that has to survive to the c++
        total = total + 1
    return total


def main() -> None:
    """Print the count"""
    print(counted(3))


if __name__ == '__main__':
    main()
