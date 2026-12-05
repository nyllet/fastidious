"""A function's name may only stand in front of its arguments

python treats a function as an ordinary value: it can be printed, compared and bound to
another name. c++ has no plain spelling for any of that here, and each shape fails
differently in the generated code - 'alias = framed' is read as a conversion to the
function's return type, 'print(framed)' takes its address, and 'framed != text' compares
a function against a string. All three are accepted python that fastidious has to refuse
rather than translate.

Only the comparison is below the floor: pylint reports W0143 comparison-with-callable
for it and mypy rejects it, while the other two score 10.00/10 and pass mypy --strict.
Those two are fastidious's own call, on the argument that the generated c++ does not
compile.

Three diagnostics are expected, one per shape. They come from the same pass, so they are
all reported together.
"""


def framed(text: str) -> str:
    """Put a value between brackets, so that its edges can be seen"""
    return '[' + text + ']'


def main() -> None:
    """Use the function's name in the three places that are not a call"""
    alias = framed
    print(alias('a'))
    print(framed)
    print(framed != 'b')


if __name__ == '__main__':
    main()
