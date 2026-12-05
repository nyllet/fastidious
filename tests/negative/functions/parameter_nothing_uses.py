"""A parameter the function never mentions

**pylint says W0613 unused-argument**, so this is the floor rather than fastidious being
strict - and the generated c++ would not compile either, an unread parameter drawing
-Wunused-parameter from a build that treats warnings as errors.

A name beginning with an underscore is exempt, that being how python says a parameter is
there to be ignored and how pylint reads it; such a one is generated `[[maybe_unused]]`.
The message names that way out.

The expected diagnostic is checked in beside this file.
"""


def greet(name: str, loudly: bool) -> None:
    """Greet without using either of them"""
    print("hello")


def main() -> None:
    """Call it"""
    greet("world", True)


if __name__ == '__main__':
    main()
