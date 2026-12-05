"""Rejected: elif written after the else it should precede

python rejects this as a SyntaxError as well: the else ends the chain, so there is
nothing for a later elif to continue. The grammar rejects it for the same reason -
an elif clause is only reachable directly after an if or another elif.
"""

def f(n: int) -> None:
    """branch on n, in the wrong order"""
    if n == 1:
        print("one")
    else:
        print("other")
    elif n == 2:
        print("two")

def main() -> None:
    """call it"""
    f(1)
