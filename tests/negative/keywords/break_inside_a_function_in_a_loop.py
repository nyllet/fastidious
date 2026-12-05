"""Rejected: break in a function whose *call* happens inside a loop

A loop around a def does not lend its break to the body: python rejects this too.
The validator resets its loop counter when it enters a function, which is what this
documents.
"""

def f() -> None:
    """break, hoping the caller's loop counts"""
    break

def main() -> None:
    """call it in a loop"""
    for i in range(3):
        print(i)
        f()
