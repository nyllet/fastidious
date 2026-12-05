"""'is' against a literal has no address to compare

fastidious translates python's `is` to `&a == &b`, because `is` asks whether two names
denote the same object and c++ has value semantics - the same question there is whether
they name the same storage. A literal has no storage of its own to point at, so
`&5` is not c++ at all and this has to be refused rather than emitted.

**python accepts this**, with a SyntaxWarning rather than an error, and answers True
here thanks to the small-integer cache. pylint refuses it too, though for its own
reason: `R0123: Comparison to literal (literal-comparison)`.

The message states the fact and the line to write; the reason it rests on is the
paragraph above. Both spellings are here because it names the operator that was written
and offers the comparison that matches it, which is the pairing python and pylint both
make: `"is not" with 'int' literal. Did you mean "!="?`, and `use '!=' when comparing
constant literals not 'is not'`.

**Comparing with None is a different rule**, not this one: None has no storage to point
at either, but what an author has to do about it is declare the variable `T | None`. See
tests/negative/datatypes/is_none_on_something_not_optional.py.
"""


def main() -> None:
    """Compare a variable against a literal with is, both ways round"""
    a: int = 5
    if a is 5:
        print("a is five")
    if a is not 6:
        print("a is not six")


if __name__ == '__main__':
    main()
