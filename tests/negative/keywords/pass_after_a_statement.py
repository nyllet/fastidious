"""Rejected: pass written after another statement in the same block

python accepts this - a pass is a no-op wherever it stands - so fastidious is
deliberately stricter here, the way it is about deprecated type comments. pylint
agrees with fastidious rather than with python, and reports W0107,
unnecessary-pass.

A pass says that a block is empty on purpose. A block that already holds a
statement is not empty, so the pass says nothing and would leave a stray ';'
behind in the generated c++.
"""

def f() -> None:
    """do something, then nothing"""
    print("before")
    pass

def main() -> None:
    """call it"""
    f()
