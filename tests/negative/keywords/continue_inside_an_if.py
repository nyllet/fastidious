"""Rejected: continue inside an if that is not itself inside a loop

An if is not a loop, so a continue in one has nothing to go round again. The check
counts enclosing loops rather than looking at the immediately enclosing block, which
is what makes this case fail as well as the plain one.
"""

def f(n: int) -> None:
    """continue when n says so"""
    if n == 4:
        continue

def main() -> None:
    """call it"""
    f(4)
