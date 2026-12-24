"""An __enter__ that needs a variable of its own

NOT SUPPORTED YET. fastidious rejects this with

    __enter__ cannot declare a variable of its own here. Its body is run by the
    constructor, which has no scope to put one in - assign to self instead

**Valid python, and mypy --strict and pylint are both content with it.**

The cause is narrow and fixable. `__enter__`'s statements are inlined into the
constructor, and a statement carries no scope of its own - `CodeGeneratingVisitor`
looks every assigned name up in the symbol table of the body it is rendering, and
`__enter__`'s table is a sibling of `__init__`'s rather than a parent. Without the
check the transpiler reports `wrong symbol table. could not find <name>`, which
describes its own internals rather than the program.

Two ways out, both real work rather than a line: give the inlined statements a scope of
their own (an ir-only block node, which would also read correctly as a pair of braces
inside the constructor), or merge `__enter__`'s symbols into the constructor's table
during lowering.

**Only a statement at the top level of `__enter__` is checked.** One nested inside an
`if` still reaches the internal message, which is the other half of the same fix.
"""


class Counter:
    """Count something when the block is entered"""

    def __init__(self, values: list[int]) -> None:
        """Remember the values"""
        self.values = values
        self.total = 0

    def __enter__(self) -> Counter:
        """Add the values up"""
        running = 0
        for value in self.values:
            running = running + value
        self.total = running
        return self

    def __exit__(self, _kind: object, _value: object, _trace: object) -> None:
        """Say what was counted"""
        print('counted ' + str(self.total))


def main() -> None:
    """Count inside a block"""
    with Counter([1, 2, 3]) as counter:
        print('inside, total is ' + str(counter.total))


if __name__ == '__main__':
    main()
