"""Rejected: continue with no loop around it

python raises SyntaxError: 'continue' not properly in loop for this, and so must
fastidious - c++ would otherwise take the continue as belonging to whatever encloses
the generated code, or refuse to compile it.
"""

def f() -> None:
    """continue without ever looping"""
    print("before")
    continue

def main() -> None:
    """call it"""
    f()
