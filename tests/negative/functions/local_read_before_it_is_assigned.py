"""A local read on a line above the one that assigns it

python resolves a local by where it is written: the name belongs to the whole function,
so reading it above the assignment raises UnboundLocalError rather than reaching for
anything outside. mypy reports `Name "user" is used before definition` and pylint says
E0601 `used-before-assignment`, so both of them refuse these as well.

The generated c++ is the other half: a local is declared where python first assigns it,
so a line above that one names a variable that does not exist yet.

**Two shapes, because the way out differs.** The first assigns below and is put right by
moving the assignment up. The second is the statement that declares the name reading it
on the way - `count = count + 1` with nothing above it - where there is nothing to move
and the name needs a value of its own first.

**A module constant is deliberately not this.** `print(LIMIT)` inside a function written
above `LIMIT = 10` runs perfectly well, python resolving that when the function is
called rather than where it is read, and both linters are content with it. So the rule
asks about a local and about nothing else.
"""


def greet() -> None:
    """Read a name assigned below"""
    print(f"hello {user}!")
    user = "alice"
    print(f"hello {user}!")


def counted() -> None:
    """Read a name on the statement that declares it"""
    count = count + 1
    print(count)


def main() -> None:
    """Call both"""
    greet()
    counted()


if __name__ == '__main__':
    main()
