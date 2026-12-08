"""An optional is true where it holds a value that is itself true

python's truth test of a `str | None` asks two things: whether it holds anything, and
whether what it holds is true. `has_value()` answers only the first, so it would call
an optional holding `""`, `0`, `False` or an empty list true where python calls it
false - and every one of those is a value a program meets.

    if text:            text.has_value() && !text.value().empty()
    if count:           count.has_value() && count.value() != 0
    if not text:        !(text.has_value() && !text.value().empty())

An optional holding something that is never false - an object - is asked only whether
it holds it. Each line below is tried with a false value, with None and with a true one.
"""


def ask(text: str | None, count: int | None, flag: bool | None, items: list[int] | None) -> None:
    """Test each kind of optional, alone, under not and beside another"""
    if text:
        print("some text")
    if not text:
        print("no text")
    if count:
        print("a count")
    if not count:
        print("no count")
    if flag:
        print("the flag")
    if items or count:
        print("items or a count")


def main() -> None:
    """Hold false values, nothing and true values in turn"""
    nothing: list[int] = []
    ask("", 0, False, nothing)
    ask(None, None, None, None)
    numbers = [1, 2]
    ask("words", 3, True, numbers)


if __name__ == '__main__':
    main()
