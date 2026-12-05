"""Rejected: a pass in a function body that already has a docstring

A pass stands in for a block that would otherwise be empty. fastidious requires a
docstring on every public function, so a documented body is never empty and the pass
stands in for nothing. pylint reports `W0107 unnecessary-pass` here too.

A block that really would be empty keeps its pass: `if ...: pass` is accepted, and so
is a private method carrying no docstring, where the pass is all that stands between
the body and a syntax error.
"""


def nothing_to_do() -> None:
    """Do nothing at all"""
    pass


def main() -> None:
    """Call it"""
    nothing_to_do()


if __name__ == '__main__':
    main()
