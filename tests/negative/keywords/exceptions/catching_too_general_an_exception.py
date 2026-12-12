"""Verify that 'except Exception' raises what it caught again

It catches whatever the program throws, the failures nobody expected included, and
a handler that keeps it hides them. pylint says W0718 broad-exception-caught, and is
content where the handler raises it again, which is what is accepted here too.

The expected diagnostic is checked in beside this file.
"""


def parse_count(text: str) -> int:
    """Answer the count a text spells, refusing anything else"""
    if text != "three":
        raise ValueError(f"not a count: {text}")
    return 3


def main() -> None:
    """Catch anything at all"""
    try:
        print(parse_count("four"))
    except Exception as e:
        print(f"something went wrong: {e}")


if __name__ == '__main__':
    main()
