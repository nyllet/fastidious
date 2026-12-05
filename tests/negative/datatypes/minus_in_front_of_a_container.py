"""A minus sign in front of something that is not a number

`-values` is written exactly like negating a number and means nothing in either
language: python raises `TypeError: bad operand type for unary -`, and c++ has no
`operator-` for a `std::vector` or a `std::string` either. Without the rule it reaches
the c++ compiler as *no match for 'operator-' (operand type is 'std::vector<int>')*,
which names a type the author never wrote.

A str, a list and a dict are here because each is a different kind to the type system
and the question is asked of the kind rather than of the spelling. An optional is
deliberately **not** refused: it is a number once it has been checked, and the rule
that governs it is the one about reading an unchecked optional.

**Both linters refuse all three** - mypy as `Unsupported operand type for unary -`
and pylint as `E1130 invalid-unary-operand-type`, which takes the file to 0.00/10 - so
this sits squarely at the floor rather than being fastidious's own call.

The expected diagnostics are checked in beside this file.
"""


def main() -> None:
    """Put a minus in front of each container"""
    text = "abc"
    values = [1, 2]
    scores = {"a": 1}
    print(-text)
    print(-values)
    print(-scores)


if __name__ == '__main__':
    main()
