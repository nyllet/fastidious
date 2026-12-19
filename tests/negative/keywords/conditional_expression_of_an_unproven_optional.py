"""A conditional expression answering an optional where nothing proves it present

`name if flag else "stranger"` answers a `str | None`, which mypy refuses for a
function returning a str. fastidious answers what the optional holds where the condition
proves it present, as in `name if name is not None else "stranger"`, and refuses it
anywhere else, where c++ would read an empty optional.
"""


def greeting(name: str | None, flag: bool) -> str:
    """Read an optional the condition says nothing about"""
    return name if flag else "stranger"


def main() -> None:
    """Greet nobody"""
    print(greeting(None, True))


if __name__ == '__main__':
    main()
