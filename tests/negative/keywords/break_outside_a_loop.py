"""Rejected: break with no loop around it

python raises SyntaxError: 'break' outside loop for this, and so must fastidious -
c++ would otherwise take the break as belonging to whatever encloses the generated
code, or refuse to compile it.
"""

def f() -> None:
    """break without ever looping"""
    print("before")
    break

def main() -> None:
    """call it"""
    f()
