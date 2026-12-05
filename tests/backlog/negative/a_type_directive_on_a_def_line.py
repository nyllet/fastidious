"""A fastidious_type directive on a def line, read and then dropped

    def take(value: int) -> int:  # fastidious_type: long long

Accepted in silence, and the signature comes out `int take(int value)`.

Two ways out, and they are different sizes. Refusing the directive where it cannot be
acted on is small and is probably right. Giving a parameter or a return a way to carry a
width is the feature behind
tests/negative/datatypes/number_wider_than_its_declaration.py, whose two halves say
different things for the same reason - a variable too narrow for its value has somewhere
to go and a return type has nowhere.

**Whichever way it goes, this spelling has to stop meaning nothing.**
"""


def take(value: int) -> int:  # fastidious_type: long long
    """Answer what it is given"""
    return value


def main() -> None:
    """Print what came back"""
    print(take(2))


if __name__ == '__main__':
    main()
