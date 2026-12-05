"""Rejected: continue written below the loop it looks like it belongs to

The continue is dedented back to the function body, so the loop has already ended by
the time it is reached. This is the shape that a reader is most likely to get wrong,
which is why it has a test of its own.
"""

def f() -> None:
    """loop, then continue outside it"""
    for i in range(3):
        print(i)
    continue

def main() -> None:
    """call it"""
    f()
