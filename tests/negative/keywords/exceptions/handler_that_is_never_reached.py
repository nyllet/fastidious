"""Verify that a handler is not written below one that catches its exceptions

ValueError is caught by the first handler, so the second is never tried. c++ tries
its handlers in the same order, and gcc warns that the second will be caught by the
earlier one - an error in the generated build. pylint says E0701 bad-except-order.

The expected diagnostic is checked in beside this file.
"""


def parse_count(text: str) -> int:
    """Answer the count a text spells, refusing anything else"""
    if text != "three":
        raise ValueError(f"not a count: {text}")
    return 3


def main() -> None:
    """Catch in the wrong order"""
    try:
        print(parse_count("four"))
    except Exception:
        print("anything")
        raise
    except ValueError as e:
        print(f"not a count: {e}")


if __name__ == '__main__':
    main()
