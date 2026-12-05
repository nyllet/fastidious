"""'is None' asks a variable that was never declared able to hold None

A variable declared `int | None` is a `std::optional<int>`, and `x is None` asks
whether it holds anything - which c++ spells `has_value()`. A plain `int` has nothing
to ask: it holds an int on every path, so the answer is the same every run, which is
the same reason a comparison of two written-out constants is refused.

**python answers it** - False, every time - and `mypy --strict` and pylint are both
content, so this is fastidious's own call. The way out is the declaration, which is
what the diagnostic names and what the message about assigning None asks for in the
same words.

Both spellings are here because the diagnostic carries the operator that was written.
"""


def main() -> None:
    """Ask a plain int whether it is None, both ways round"""
    counted: int = 5
    if counted is None:
        print("nothing")
    if counted is not None:
        print(counted)


if __name__ == '__main__':
    main()
