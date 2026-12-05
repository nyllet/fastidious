"""Rejected: a name declared inside a for body, used after the loop

**python accepts this** - it has function scope, so `found` survives the loop. Every
file in this family documents the same difference from a different angle; see
if_else_branch_local_escapes.py for the if/else one. Each block kind needs its own,
because each is walked by its own code path.

fastidious has block scope, and the generated c++ declares `found` inside the braces,
so the name dies with the body that declared it:

    'found' has not been declared

Without the rule the c++ compiler refuses it instead, with `'found' was not declared in
this scope` - fastidious's own rule enforced by the wrong tool, in c++'s vocabulary,
one stage too late. It takes one line to lose: `SemanticValidator::visit(ForStatementNode)`
sets the current symbol table to the loop's, and if it did not put the enclosing one
back, **every statement after the loop would be checked inside the loop's scope**.
"""


def total_of(values: list[int]) -> None:
    """Add the values up, then announce the last one seen"""
    for value in values:
        found = value
    print(found)


def main() -> None:
    """Call it"""
    total_of([1, 2, 3])


if __name__ == '__main__':
    main()
