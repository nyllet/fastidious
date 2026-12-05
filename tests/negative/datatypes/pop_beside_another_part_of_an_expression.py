"""Popping where the order would decide the answer

python works an expression out left to right. c++ fixes that order for a stream of '<<'
and for a braced list, and leaves it to the compiler for an operator's operands and for
a call's arguments - so a pop standing beside anything else in one expression can agree
with python or not, and nothing says which.

A str makes it visible: `words.pop() + words.pop()` is 'betaalpha' read left to right and
'alphabeta' read the other way, and both are legal c++ for the same line.

**python and both linters are content with every line below**, so this is fastidious's
own call, and it is the one a silent wrong answer always gets.

The rule is about any call that changes something, of which a pop is one shape. It asks
only whether the call changes anything, not whether the rest of the expression reads what
it changed - so a pop beside a number is refused too, although it would agree. That is the
honest answer: an expression's parts cannot be shown to be independent of a side effect
without knowing what each of them touches.

The three shapes here are the three regions c++ leaves unsequenced: an operator, a call's
arguments, and an f-string, which is joined with '+' wherever it is stored rather than
streamed.

The expected diagnostics are checked in beside this file.
"""


def collect(first: int, second: int) -> int:
    """Answer the pair as one number"""
    return first * 100 + second


def main() -> None:
    """Pop where the order would decide"""
    words = ["alpha", "beta"]
    joined = words.pop() + words.pop()
    print(joined)
    values = [1, 2]
    print(collect(values.pop(), values.pop()))
    more = ["x", "y"]
    spelled = f"{more.pop()}{more.pop()}"
    print(spelled)


if __name__ == '__main__':
    main()
