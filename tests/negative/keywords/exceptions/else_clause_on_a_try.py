"""Verify that a try statement has no else clause

python runs the else block when the body raised nothing, outside the reach of the
handlers. c++ has no such clause, and the two places its statements could go each
mean something else: at the end of the body the handlers catch what they raise, and
after the try statement they run after a handler too, unless it returns or raises.

The expected diagnostic is checked in beside this file.
"""


class ParseError(Exception):
    """Raised for text that is not a number"""


def parse(text: str) -> int:
    """Raise ParseError for anything but one"""
    if text != "one":
        raise ParseError(f"not a number: {text}")
    return 1


def main() -> None:
    """Print the number, or what went wrong"""
    try:
        number = parse("one")
    except ParseError as e:
        print(e)
    else:
        print(number)


if __name__ == '__main__':
    main()
