"""Parentheses wrapping the whole of what follows a keyword, which say nothing

    if (counted == 1):

**pylint rejects it**: `C0325: Unnecessary parens after 'if' keyword
(superfluous-parens)`, and fastidious says so in its words rather than leave it to a
linter the author may not run. It is the same after `elif`, `while`, `return`, `del`, an
`assert` with no message, a plain `=` and a `not` that nothing follows.

**Only brackets round the whole of it count**, as they do for pylint: `if (counted) ==
1:` and `not (a) and b` are different things entirely, and
tests/regression/keywords/brackets_that_say_something.py holds those. So does a pair of
brackets over more than one line, which is how a long line is wrapped.

**The space after `if` is deliberate.** Written `if(counted == 1):` the line draws a
second complaint, flake8's `E275 missing whitespace after keyword`, which has a file of
its own: tests/backlog/negative/a_block_keyword_run_into_its_bracket.py.

The expected diagnostics are checked in beside this file.
"""
import sys


def count_down(counted: int) -> bool:
    """Bracket the whole of what each keyword is followed by"""
    if (counted == 1):
        print('one argument')
    elif (counted == 2):
        print('two arguments')
    while (counted > 3):
        counted = counted - 1
    assert (counted < 100)
    left = (counted + 1)
    del (left)
    return not (counted)


def main() -> None:
    """Count the arguments"""
    print(count_down(len(sys.argv)))
    return (None)


if __name__ == '__main__':
    main()
