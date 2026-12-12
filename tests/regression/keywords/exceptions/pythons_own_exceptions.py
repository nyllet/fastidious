"""Raise and catch python's own exceptions, and catch more than one way

ValueError is std::invalid_argument and IndexError std::out_of_range - the one at()
throws, so an index past the end is caught as an IndexError just as python raises
one. 'except Exception' catches std::exception, which is whatever a program throws,
and is written where the handler raises it again - pylint's W0718 refuses it
anywhere else. A handler with no name catches without one, several handlers are
tried in the order written, and a bare 'raise' throws again what the handler caught.

What std::out_of_range says for an index is the standard library's text rather than
python's, so the handler here writes a message of its own. A dict's at() throws it too
for a key that is not there, where python raises KeyError, so 'except IndexError'
catches that as well.
"""


class NegativeError(ValueError):
    """A value that is negative where it may not be"""


def parse_count(text: str) -> int:
    """Answer the count a text spells, refusing anything else"""
    if text == "minus":
        raise NegativeError("a count cannot be negative")
    if text != "three":
        raise ValueError(f"not a count: {text}")
    return 3


def third(values: list[int]) -> int:
    """Answer the third value"""
    return values[2]


def checked(text: str) -> int:
    """Parse a count, noting a failure before letting it go on"""
    try:
        return parse_count(text)
    except Exception:
        print(f"could not parse {text}")
        raise


def main() -> None:
    """Catch each kind of exception in turn"""
    try:
        print(parse_count("three"))
        print(parse_count("four"))
    except ValueError as e:
        print(f"ValueError: {e}")
    few: list[int] = []
    for number in range(1):
        few.append(number)
    try:
        print(third([1, 2, 3]))
        print(third(few))
    except IndexError:
        print("there is no third value")
    try:
        print(parse_count("minus"))
    except NegativeError as e:
        print(f"NegativeError: {e}")
    except ValueError as e:
        print(f"some other ValueError: {e}")
    try:
        print(checked("five"))
    except ValueError as e:
        print(f"caught again: {e}")


if __name__ == '__main__':
    main()
