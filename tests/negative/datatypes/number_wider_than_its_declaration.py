"""A whole number with more in it than the type it is declared as

fastidious spells a whole number `int` and reaches for `long long` only where a literal
will not fit one, which `tests/regression/data_types/large_integers.py` covers. Where a
declaration says what the type is, that is what the value has to fit: narrowing it to
the declaration would store a different number, and the c++ compiler says nothing about
it, the conversion being perfectly legal.

The two shapes differ in what can be done about them, so they carry different messages.
A variable can be given the room in so many words - `# fastidious_type: long long` - and
the message says so. **A return type cannot**: there is nowhere to write a c++ width on
a signature, so the only answer is a number an `int` holds. Both are reported together,
the rule living in one pass.

**python is content with all of it**, mypy is clean and pylint scores this 10.00/10, so
this is fastidious's own call. It follows from a fastidious `int` being a c++ `int`,
which README lists among the differences from python.

**A return type having nowhere to ask for the room is the open question.** The spelling
an author would reach for parses and is then ignored - `def answer() -> int:
# fastidious_type: long long` generates `int answer()` - which has a file of its own in
tests/backlog/negative/a_type_directive_on_a_def_line.py. Spelling the c++ type in the
annotation instead answers *unknown type hint: 'long' is not a class*, which is what any
bare name that is not a builtin gets: honest for a typo, and confusing for somebody
naming a c++ type on purpose.

So there are two shapes to choose between, and the choice is a language decision rather
than a missing branch: a directive on the `def` line, which keeps c++ spellings in the
one place they already live, or letting an annotation name a c++ type, which would make
`-> long` mean something while `-> int` went on meaning python's int. Until one is
chosen the second message below is the end of the road rather than advice.

The expected diagnostics are checked in beside this file.
"""

LIMIT = 36809551617


def answer() -> int:
    """Answer something that does not fit the declaration"""
    return LIMIT


def main() -> None:
    """Declare a variable too narrow for its value"""
    counted: int = 36809551617
    print(counted)
    print(answer())


if __name__ == '__main__':
    main()
