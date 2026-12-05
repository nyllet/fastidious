"""Calling a user-defined function that returns nothing

A call written as a statement rather than as part of an expression - `greet("world")`
on a line of its own - is an `ExpressionStatement` holding a `CallExpr`, and codegen
writes it followed by a semicolon. There is no separate node for it.

It is worth saying because a statement-shaped call looks as though it ought to have a
node of its own, and does not need one: a `CallExpr` already knows how to write itself,
and `ExpressionStatement` already knows to follow a statement with a semicolon. This
file covers that route - no arguments, one argument, several, and a void method on a
class.
"""

import sys


class Counter:
    """Something with a void method"""

    def __init__(self, start: int) -> None:
        """Remember where we started"""
        self.value = start

    def report(self) -> None:
        """Print the current value"""
        print(f"counter is {self.value}")


def greet(who: str) -> None:
    """Say hello to someone"""
    print(f"hello, {who}")


def announce() -> None:
    """Take no arguments at all"""
    print("announcing")


def describe(name: str, count: int) -> None:
    """Take more than one argument"""
    print(f"{name} appears {count} times")


def main() -> None:
    """Call each of them as a statement"""
    announce()
    greet("world")
    describe("token", len(sys.argv))

    counter = Counter(len(sys.argv))
    counter.report()


if __name__ == '__main__':
    main()
