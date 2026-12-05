"""A keyword that opens a block, written hard against its bracket

    if(counted) == 1:

`if`, `elif` and `while` are words, so this runs a keyword into a bracket and the two
have to be taken apart before either can be read. That is the argument
tests/negative/syntax/keyword_with_no_space_beside_it.py already makes for `is`, `in`
and `as`; these three are the keywords it does not reach.

**python runs it, `mypy --strict` and pyflakes3 are clean and pylint scores it
10.00/10**, so the refusal would be fastidious's own. **flake8 reports all three lines**,
as `E275 missing whitespace after keyword`.

**Only part of each condition is bracketed, and that is what isolates the subject.**
Wrap the whole of one and pylint reports C0325 as well, which is the complaint next door
- tests/backlog/negative/superfluous_parentheses_after_a_keyword.py. With the brackets
where they are, there is nothing wrong with these lines but the missing space.

**The mechanism exists and is asked at eight sites, none of them a block keyword.**
`requireSpaceAround` in the grammar's `%code` block asks whether two locations meet, and
takes a left neighbour as well as a right one. A keyword opening a statement has no left
neighbour, so what it wants is the half of that question that asks about the right.

It must not be a lexer rule spelled `"if "`, which turns `if(` away by letting it fall
through to the NAME rule - and that complains about the keyword rather than about the
space.
"""
import sys


def main() -> None:
    """Ask three questions with the keyword run into a bracket"""
    counted = len(sys.argv)
    if(counted) == 1:
        print('one argument')
    elif(counted) == 2:
        print('two arguments')
    while(counted) != 0:
        counted = counted - 1
    print(counted)


if __name__ == '__main__':
    main()
