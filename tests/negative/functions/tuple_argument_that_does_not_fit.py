"""A tuple argument whose width or elements do not match what the parameter declares.

A tuple is the one container whose shape is entirely known: its width is part of its
type and so is the type at each position. So an argument can fit by kind - both sides
are tuples - and still be the wrong thing to pass, which is what the two calls here
are about. mypy rejects both, with "Argument 1 to "describe" has incompatible type".

The element case is the one worth having. Without it a float standing where an int is
declared is narrowed on the way in: the program builds, runs, and prints 0 where python
prints 0.1. A width mismatch fails to build instead, which is loud rather than silent.

Both calls are reported at once, the rule living in one pass.
"""


def describe(pair: tuple[int, str]) -> None:
    """Print a pair."""
    print(pair)


def main() -> None:
    """Call it twice, each time with a tuple that does not fit."""
    describe((0.1, "one"))
    describe((1, "one", 2))
