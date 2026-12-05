"""Arithmetic between numbers of different kinds answers the wider of them

python widens the way c++ does - a bool is an int is a float - and it widens whichever
side the wider number is written on. Answering the left operand instead is wrong two
ways at once, and printing sees both:

    1 + 1.0           an int, streamed as c++ streams a double: '2' for python's '2.0'
    [1 + 0.5, 2, 3]   a list of int holding a double, which does not compile

`True + True` is the third shape. python calls it 2 and mypy calls it an int, so an
answer of 'bool' refuses the `int` declaration below, which both of them accept.

**Every float here is whole on purpose.** `3 + 0.5` prints 3.5 whatever the rule
answers, the value being one c++ and python write the same way - so a line with a
fraction in it would demonstrate nothing.

**The two repetitions are the boundary**, and they are declared rather than printed
because printing cannot see a type: a count is a number and a repeated str is not, so
the answer is the str's on either side. A rule asking only whether *one* operand is a
number hands back the count instead, and a `str` declaration is what catches it.
"""


def main() -> None:
    """Add and multiply numbers of both kinds, either way round"""
    print(1 + 1.0)
    print(1.0 + 1)
    print(2 * 1.5)
    print(2 + 3)
    print(True + 1.0)
    counted: int = True + True
    print(counted)
    values = [1 + 0.5, 2, 3]
    print(values)
    dashes: str = "-" * 3
    print(dashes)
    leading: str = 3 * "-"
    print(leading)


if __name__ == '__main__':
    main()
