"""A loop variable the body never reads

Four shapes, one rule. A loop binds a name each turn and the body here never reads it,
which **pylint reports as W0612 unused-variable** in every one of them - so this sits at
the floor rather than being a rule of fastidious's own.

For three of the four the generated c++ does not compile either, which is the sharper
argument: a range-for variable nothing reads draws -Wunused-variable, and a two-name
loop whose pair is untouched draws *unused structured binding declaration*, from a
generated project that treats warnings as errors.

**The counted loop is the exception and is refused anyway.** `for index in range(3)`
becomes `for (int index = 0; index < 3; ++index)`, where the loop's own condition reads
the variable, so that one compiles perfectly well. It is refused on pylint's word alone,
because the alternative is the same python being accepted over a range and refused over
a list - a distinction the author cannot see from what they wrote.

The way out the message names is the underscore, which is how both languages say a name
is there to be ignored; `tests/regression/keywords/ignored_loop_variable.py` is that
side of it, and `underscore_loop_variable_that_is_read.py` asks the claim the other way
round.

The expected diagnostics are checked in beside this file.
"""


def main() -> None:
    """Walk four things without reading what each turn bound"""
    values = [1, 2, 3]
    scores: dict[str, int] = {"zebra": 8}
    text = "abc"
    total = 0
    for item in values:
        total = total + 1
    for letter in text:
        total = total + 1
    for index in range(3):
        total = total + 1
    for name, score in scores.items():
        total = total + 1
    print(total)


if __name__ == '__main__':
    main()
