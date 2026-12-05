"""A slice of a list or a string should work

NOT SUPPORTED YET. fastidious rejects this with

    slicing is not supported yet

**The rule hands back a real node**, and that matters more than the message. A rule
that parsed a slice into a null expression would let it travel on until something asked
it for a type: `SemanticValidator::visit(AssignStatementNode*)` would usually be first
and would die on `asn->getRightExpression()->getType()`. In a return statement it would
not crash at all - `return w[1:]` would quietly generate `return;`, a different value
in a different program. Reporting the error and handing back the bare name keeps the
tree well formed.

A `slice` nonterminal carrying no value spells all four shapes, and the one place it is
used is the one place that reports - so the same construct gets the same story whichever
way it is written, rather than three of them saying "unexpected COLON":

    w[1:]  w[:2]  w[1:2]  w[:]     slicing is not supported yet

Implementing it means deciding what a slice becomes in c++. `std::span` is the obvious
answer for a list that is only read, but python's slice **copies**, so
`std::vector<T>(begin + 1, end)` is the faithful one; and a str slice wants
`std::string::substr`. A negative index counts from the end, which neither of those
does on its own.
"""


def main() -> None:
    """Print everything but the first element"""
    words = ["alpha", "beta", "gamma"]
    print(words[1:])


if __name__ == '__main__':
    main()
