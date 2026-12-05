"""Rejected: break inside an if that is not itself inside a loop

An if is not a loop, so a break in one has nothing to leave. The check counts
enclosing loops rather than looking at the immediately enclosing block, which is
what makes this case fail as well as the plain one.
"""

def f(n: int) -> None:
    """break when n says so"""
    if n == 4:
        break

def main() -> None:
    """call it"""
    f(4)
