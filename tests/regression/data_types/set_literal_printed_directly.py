"""A set literal printed where it stands, rather than through a variable

`tests/regression/data_types/sets.py` never prints a set, and for a good reason: hash
order is unspecified in both languages and randomised per process for strings in
python, so the same program prints differently from one run to the next. Everything
there goes through `sorted()`.

**A one element set has no order to vary**, so it can be printed directly and compared,
which is what makes this a regression test rather than an extension.

It covers the one path sets.py cannot reach: `ir::SetExpr::getType()`. Codegen asks an
expression for its type when it writes it, and a set that arrives through a variable is
a NameExpr by then - so unless a literal is written where codegen has to ask, nothing
ever puts that question to a *lowered set literal*.

The empty case is refused rather than printed - see
tests/negative/datatypes/empty_container_with_no_declared_type.py, which documents
what an empty one would otherwise print.
"""


def main() -> None:
    """Print a one element set literal, directly and through sorted()"""
    print({42})
    print(len({42}))
    print(sorted({3, 1, 2}))


if __name__ == '__main__':
    main()
