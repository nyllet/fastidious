"""An argument the parameter it stands in front of cannot hold

A call meets a declaration in four shapes and all four are here: a plain function, a
method reached through an object, a class being built through its `__init__`, and an
optional standing where the plain type it holds was declared.

The counting rule beside this one asks how many arguments a call passes; this asks
what each of them is. Both are questions about the declaration rather than about the
call, which is why the parameter types travel on the symbol the call reaches.

Without the rule each one reaches the c++ compiler instead, which answers *invalid
conversion from 'const char*' to 'int'* about a signature fastidious wrote rather than
about the python. The optional is the sharpest of the four: `std::optional<int>`
converts from an int but not to one, so `lookup(found)` is *cannot convert
'std::optional<int>' to 'int'*.

**mypy refuses all four**, as `Argument 1 ... has incompatible type`, so this is the
floor. pylint is content with every one of them, having no type inference to ask.

An int standing where a float is declared is deliberately **not** refused, python
promoting it and c++ doing the same - `tests/regression` covers that direction.

The expected diagnostics are checked in beside this file.
"""


class Dog:
    """A dog with a name"""

    def __init__(self, name: str) -> None:
        """Remember the name"""
        self.name = name

    def greeted(self, greeting: str) -> None:
        """Say hello to this dog"""
        print(greeting + self.name)


def greet(name: str) -> None:
    """Greet one person"""
    print('hello ' + name)


def lookup(wanted: int) -> int | None:
    """Answer the number when it is the one we know, and None when it is not"""
    if wanted == 1:
        return wanted
    return None


def main() -> None:
    """Call all four wrongly"""
    greet(5)
    dog = Dog(5)
    dog.greeted(5)
    found = lookup(1)
    if lookup(found) is None:
        print('nothing came back')


if __name__ == '__main__':
    main()
