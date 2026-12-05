"""Rejected: pass written before another statement in the same block

The mirror image of pass_after_a_statement.py, and the same complaint: whichever
order they are written in, the pass is the statement that does nothing, so the pass is
what gets reported. pylint says the same of both, W0107 unnecessary-pass.
"""

def f() -> None:
    """do nothing, then something"""
    pass
    print("after")

def main() -> None:
    """call it"""
    f()
