"""A parameter that may be left out, and a local that may hold nothing

    name: str | None = None      const std::optional<std::string>& name = std::nullopt
    if name is None:             if (!name.has_value())
    f"Hello, {name}!"            name.value(), in the branch that has proved it

An optional parameter is the shape that needs no help: the default says what it may be
left out as, and `std::nullopt` says the same in c++. `describe` is the other half,
declaring an optional with no default at all.

**The else branch is what makes this more than a declaration test.** `name` is an
optional there as much as in the branch above, and the only thing that makes reading it
legal is the check in front of it - so the generated code reaches the value rather than
asking a runtime header to describe the box around it.

A local may be declared optional too, which is the way round a bare `value = None`
having no type for the optional to hold. Both locals are read three ways: through a
function that checks them, printed after a check of their own, and as a condition,
since python calls an absent optional false and `has_value()` answers exactly that.
"""


def greet(name: str | None = None) -> None:
    """Greet someone, or nobody in particular"""
    if name is None:
        print("Hello, stranger!")
    else:
        print(f"Hello, {name}!")


def describe(value: int | None) -> str:
    """Say what an optional holds"""
    if value is not None:
        return "it holds something"
    return "it holds nothing"


def main() -> None:
    """Greet both ways, and look inside a declared optional"""
    greet()
    greet("Alice")
    empty: int | None = None
    filled: int | None = 42
    print(describe(empty))
    print(describe(filled))
    if empty is not None:
        print(empty)
    if filled is not None:
        print(filled)
    if filled:
        print("a present optional is true")
    if not empty:
        print("an absent one is false")


if __name__ == '__main__':
    main()
