"""A tuple element must have the type its position was declared with

`t: tuple[int, str] = (1, 2)` is the same width as it claims but the second element is
an int where a str was declared.

**mypy rejects it too**. This is one half of the tuple check; see
tests/negative/datatypes/tuple_of_the_wrong_width.py for the other. An int
where a **float** was declared is still fine, exactly as for a plain variable and
exactly as mypy has it: `t: tuple[float] = (1,)` is accepted by both.
"""


def main() -> None:
    """Declare (int, str) and assign (int, int)"""
    t: tuple[int, str] = (1, 2)
    print(t)


if __name__ == '__main__':
    main()
