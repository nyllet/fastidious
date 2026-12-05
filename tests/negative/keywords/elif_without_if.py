"""Rejected: elif with no if for it to continue

An elif is only meaningful as the continuation of an if - it is parsed as another
if standing where that if's else would be, so with no if above it there is nothing
to attach it to. python rejects it too, as a SyntaxError.

The same message covers elif written *after* an else, which is equally invalid: once
the else has been taken there is no chain left to extend.
"""

def f(n: int) -> None:
    """branch on n, without ever opening the branch"""
    elif n == 2:
        print("two")

def main() -> None:
    """call it"""
    f(1)
