"""An elif branch that falls through, in a function that promises a value

The sibling file `no_return_on_every_path.py` covers a function that returns from no
path at all and one that returns from the first of two. This is the chain: the `if`
returns, the `else` returns, and the branch between them does not - so a call landing
there reaches the end of the function with nothing to answer.

Walking an if/elif/else means following the chain to its end rather than reading the
first branch and stopping, which is the whole subject here: a rule that looked only at
the `if` and the `else` would accept this.

**mypy says `Missing return statement` and pylint says R1710 inconsistent-return-
statements**, so this sits at the floor. python runs it and answers None, which is the
quiet way to be wrong.

The expected diagnostic is checked in beside this file.
"""


def ranked(score: int) -> str:
    """Answer on two of three paths"""
    if score == 3:
        return 'high'
    elif score == 2:
        print(score)
    else:
        return 'low'


def main() -> None:
    """Ask it"""
    print(ranked(3))


if __name__ == '__main__':
    main()
