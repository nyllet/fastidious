"""Rejected: pass sharing an else branch with a real statement

The then branch is covered by pass_not_alone_in_an_if_branch.py. This one exists
because the two branches are walked by separate code paths: a whole-scope rule reached
through one is not thereby reached through the other, so both need a test.
"""

def f(n: int) -> None:
    """look at n"""
    if n == 1:
        print("one")
    else:
        pass
        print("other")

def main() -> None:
    """call it"""
    f(1)
