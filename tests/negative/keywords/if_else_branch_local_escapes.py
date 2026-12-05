"""Rejected: a name declared inside an if branch, used after the block

python has function scope, so verdict survives the if/else and this runs. fastidious
has block scope - one of the semantic differences README.md lists - so the name dies
with the branch that declared it, exactly as it would in the generated c++.

Assigning in both branches does not help: they are two scopes, not one.
"""

def classify(number: int) -> None:
    """decide, then announce"""
    if number == 2:
        verdict = "the one"
    else:
        verdict = "not the one"
    print(f"{number} is {verdict}")

def main() -> None:
    """call it"""
    classify(2)
