"""Parentheses wrapping a whole condition, which say nothing

    if (counted == 1):

**pylint rejects it**: `C0325: Unnecessary parens after 'if' keyword
(superfluous-parens)`. So the lint gate this project holds its own python to already
refuses the shape, and fastidious should say so itself rather than leave it to a linter
the author may not run.

**The space after `if` is deliberate.** Written `if(counted == 1):` the line draws two
complaints rather than one - pylint's C0325 and flake8's `E275 missing whitespace after
keyword` - where a file here holds one shape, so that the day fastidious turns this away
the diagnostic can only be about the parentheses. A keyword run into its bracket is a
rule of its own and has a file of its own,
tests/backlog/negative/a_block_keyword_run_into_its_bracket.py.

Doing it needs the ast to remember that an expression was parenthesised:
`primary_expression: LPAR expression RPAR` hands back what the brackets held, so by the
time any rule could ask, they are gone. `elif` and `while` want the same rule, and pylint
flags `return(x)` and `not(x)` the same way.

**Something else is waiting on the same thing.** A chained comparison cannot be
translated until the ast remembers parentheses either, `(a == b) == c` and `a == b == c`
meaning different things to python and arriving here identical -
tests/backlog/keywords/chained_comparison.py.

**Only parentheses round the whole condition draw C0325**, which is the trap in writing
this: `if (counted) == 1:` scores 10.00/10 and is a different thing entirely. Taking the
space out of that one is what
tests/backlog/negative/a_block_keyword_run_into_its_bracket.py is about, and putting
something against `is`, `in` or `as` the same way is
tests/negative/syntax/keyword_with_no_space_beside_it.py.
"""
import sys


def main() -> None:
    """Ask a question with brackets round the whole of it"""
    counted = len(sys.argv)
    if (counted == 1):
        print('one argument')


if __name__ == '__main__':
    main()
