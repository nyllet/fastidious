"""A trailing comment is allowed wherever a statement ends

Every statement that ends a line takes one: `return`, `pass`, `def`, `if`, `elif`,
`while`, `with` and `for`, as well as an ordinary statement. A rule that took only
`NEWLINE` would make the comment a parse error - `syntax error, unexpected COMMENT,
expecting NEWLINE` - which is a surprising thing to be told about a comment.

Each rule ends in `end_of_line` rather than `NEWLINE`, which is the nonterminal
that already meant "a newline, or a comment and then a newline", and each attaches the
comment to the statement it belongs to. On a line that opens a block the comment is
written after the brace, where python had it. The `with` line is covered by
tests/regression/files/with_open.py instead, that being where a `with` can be
written at all.

**`class` and `import` are deliberately left out.** Both would parse a trailing comment
and then drop it - a ClassDef becomes a header of its own, and an import emits nothing
at all - and accepting a comment only to discard it is worse than refusing it, in a
project that treats comments as statements. So they stay a parse error until there is
somewhere to put them: for a class that is probably above the `class` line in the
generated header, beside the docstring, and for an import above the `#include` it turns
into. `import sys  # for argv` is common enough to be worth doing.
"""

import sys


def size_of(values: list[int]) -> int:  # a comment on a def
    """Count the values"""
    if len(values) == 0:  # the empty case
        return 0  # nothing to count
    total: int = 0
    while total == 0:  # runs once
        total = len(values)
    return total  # the answer


def classify(count: int) -> None:
    """Say something about the count"""
    if count == 0:  # none at all
        print("empty")
    elif count == 1:  # exactly one
        print("single")
    else:
        print("several")


def main() -> None:
    """Exercise a comment on each kind of line"""
    numbers: list[int] = [1, 2, 3]
    print(size_of(numbers))
    classify(len(numbers))
    classify(0)
    if len(sys.argv) == 0:
        pass  # nothing to do


if __name__ == '__main__':
    main()
