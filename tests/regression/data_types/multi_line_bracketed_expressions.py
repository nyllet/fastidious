"""An expression in brackets may span several lines

python calls this implicit line joining: inside (), [] or {} a newline does not end the
statement. It is how any collection longer than a line is written, so it is the normal
way to write real data rather than an unusual one - and since fastidious reads at most
120 characters a line, it is also the only way to write a long one at all.

**The newline is still a token; the parser is just not handed it.** Inside brackets the
lexer stays out of the BOL state, so no INDENT or DEDENT comes of a continuation line,
and the newline is reported only when `LexerState::reportNonLogicalNewlines` is set -
which only `tools/tokenizer.cpp` does, that being what is diffed against CPython's
tokenize. CPython reports NL there too.

**That is what keeps this file a regression test.** A lexer that swallowed the newline
outright would need no flag, and every multi-line file would then differ from CPython's
token stream and belong in tests/deviations instead. The grammar has no rule for a
newline in brackets and needs none, which is also why its zero-conflict property under
`-Wall -Werror -Weverything` is not at stake here.

A blank line inside brackets is a separate lexer rule and needs the same treatment,
which is why there is one in the list below.

Every bracketed form is here, because they are one rule rather than five: a list, a
dict, a tuple, a call's arguments and a def's parameters. The dict is deliberate: a
collection of key-value pairs is the thing most often written across lines, and so the
form most worth proving.
"""


def add(first: int,
        second: int) -> int:
    """Add two numbers, with the parameters declared over two lines"""
    return first + second


def main() -> None:
    """Write each kind of bracketed thing across several lines"""
    numbers = [1,
               2,

               3]
    scores: dict[str, int] = {"a": 1,
                              "b": 2}
    pair: tuple[int, str] = (7,
                             "seven")
    print(numbers)
    print(scores)
    print(pair)
    print(add(1,
              2))


if __name__ == '__main__':
    main()
