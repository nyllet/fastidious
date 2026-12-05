"""A keyword argument that names a parameter standing somewhere else

**This is a decision about reading the python, not about what c++ can say.** fastidious
has everything it would need to reorder the values: it knows what the function declares,
which is how it checks that a keyword names the parameter in front of it, and writing
the values in another order is no harder than writing them in this one.

The argument is about whoever reads the call next. An author who names every argument
can as easily name them in the order the function declares them, and one who does not
leaves a reader asking whether the order carries a meaning or is a slip - a question the
call cannot answer. Refusing it keeps every call that names its arguments readable the
same way round.

**The same call written in declaration order is accepted** - see
tests/regression/keywords/keyword_arguments.py. The keyword is checked against the
parameter standing in that position and then dropped, which is safe precisely because it
was checked.

**python, mypy and pylint all accept this file** (pylint scores it 10.00/10), so this is
one of the places fastidious is stricter than its linters, and deliberately so.
"""


def greet(name: str, loud: bool) -> None:
    """Greet someone, loudly or not"""
    print(name)
    print(loud)


def main() -> None:
    """Call it with the arguments named out of order"""
    greet(loud=True, name="world")


if __name__ == '__main__':
    main()
