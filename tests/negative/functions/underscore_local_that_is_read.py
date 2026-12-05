"""A local that says it is ignored, and is then read

The same claim as a parameter's, and checked the same way: a leading underscore says
nothing reads this name, which is what exempts it from `local_nothing_reads.py`'s rule
and what makes the declaration `[[maybe_unused]]`. Reading it makes the claim false.

**Neither linter objects** - pylint's convention only suppresses its own warning - so
the argument is fastidious's own: a name that does not mean what it says is worse than
no convention at all, because the next reader believes it.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Work something out, say it will be ignored, then use it"""
    _total = len("hello")
    print(_total)


if __name__ == '__main__':
    main()
