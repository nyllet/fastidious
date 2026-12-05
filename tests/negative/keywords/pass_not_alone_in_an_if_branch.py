"""Rejected: pass sharing an if branch with a real statement

The rule is per block, not per function, so it has to reach a nested one. This case
is why SemanticValidator walks a scope through its StatementList rather than
iterating the statements itself - doing the latter skipped the whole-scope rules.
"""

def f(n: int) -> None:
    """look at n"""
    if n == 1:
        pass
        print("one")

def main() -> None:
    """call it"""
    f(1)
