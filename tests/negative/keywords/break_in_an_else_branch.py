"""Rejected: break in an else branch that no loop encloses

Same reason as break_inside_an_if.py, on the other branch: an if is not a loop, and
the else path is walked separately from the then path.
"""

def f(n: int) -> None:
    """look at n"""
    if n == 1:
        print("one")
    else:
        break

def main() -> None:
    """call it"""
    f(1)
