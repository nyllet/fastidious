"""A call on the left of 'or', used as a value

`a or b` is written `a ? a : b` in c++, which reads `a` once to test it and again to
answer it. For a name that is the same thing. For a call it is two calls where python
makes one, and whatever the function does besides answering, it does twice:

    the c++ for 'or' reads this operand twice, where python reads it once: give it a
    name first and use the name here

The right operand is read once either way, so `name or fallback()` is accepted.
"""


def fallback() -> str:
    """Announce the call, which is how a second one would show"""
    print("asked for a fallback")
    return "nobody"


def main() -> None:
    """Use a call as the left operand"""
    print(fallback() or "stranger")


if __name__ == '__main__':
    main()
