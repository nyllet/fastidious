"""A name assigned in the main guard and never read

`tests/negative/functions/local_nothing_reads.py` is the same rule asked of a function
body. This is the other place it applies, and the reason is the generated c++: the
statements under `if __name__ == '__main__':` become the body of `main()`, so a name
declared here is a local there, and a local nothing reads is dead code that
`-Wunused-variable` refuses in a build that treats warnings as errors.

Without this the same program would be refused inside a function and accepted here,
which is fastidious disagreeing with itself about one piece of python.

**pylint does not report this one**: W0612 unused-variable is asked of function scope,
and the main guard is module level, so this file scores 10.00/10 and mypy is clean.
The rule is therefore fastidious's own, resting on what the block becomes rather than
on what a linter asks for.

The way out is the one the message names and that every other local has: a leading
underscore says the name is there to be ignored, and generates `[[maybe_unused]]`.

The expected diagnostic is checked in beside this file.
"""


class Greeter:
    """Say hello when built"""

    def __init__(self) -> None:
        self.name = 'world'
        print('hello ' + self.name)


if __name__ == '__main__':
    greeter = Greeter()
