"""An f-string placeholder holding a str literal

NOT SUPPORTED YET:

    syntax error, unexpected STRING, expecting NAME

python 3.12 lets a placeholder hold a string literal, in the other quote or the same
one, and two shapes reach for it all the time: joining a list for printing, and
choosing between two words. The grammar's `fstring_expression` begins with a name, so
a placeholder beginning with a literal is refused before anything else is looked at.
The conditional expression also needs the wider placeholder that
fstring_with_an_expression.py is waiting for.
"""


def summary(words: list[str], done: bool) -> str:
    """The words joined, and whether the work is done"""
    return f"{', '.join(words)}: {'done' if done else 'pending'}"


def main() -> None:
    """Summarise twice"""
    print(summary(["alpha", "beta"], True))
    print(summary(["gamma"], False))


if __name__ == '__main__':
    main()
