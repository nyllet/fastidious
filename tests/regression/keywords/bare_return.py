"""A bare return from a function declared -> None

`return` on its own is how a function that answers nothing returns early, and c++
spells it the same way - `visit(ir::ReturnStatement)` writes `return` with no
expression behind it.

`return None` says the same thing in python and is refused here: it reads as though a
value could come back, where the annotation says none can. See
tests/negative/type_hints/incompatible_return_type.py. The place `return None` is the
right thing to write is a function declared `-> int | None`, where it is the only way
to answer the empty optional - return_none_from_an_optional.py.
"""


def announce(what: str) -> None:
    """Print a line, or say there was nothing to print"""
    if not what:
        print("nothing to announce")
        return
    print(what)


def main() -> None:
    """Call it both ways"""
    announce("hello")
    announce("")


if __name__ == '__main__':
    main()
