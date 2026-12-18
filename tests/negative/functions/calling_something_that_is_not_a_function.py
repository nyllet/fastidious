"""Brackets after something that is not a function

Only a name or a member access may stand in front of a call's brackets - a function, a
class, or a method. The seven shapes below put something else there, and each one reaches
the c++ compiler as *expression cannot be used as a function*, a complaint about a shape
the author never wrote.

**python raises TypeError on every one and pylint says E1102 not-callable**, so this is
the floor rather than a rule of fastidious's own.

The question is about what was *written*, not about a type, which is why it is asked in
SemanticValidator: that pass runs before type inference, so the computed callee below
has no type to report yet. Each shape is named for what stands there - a number, a str,
a bool, a container, what a call answered, a value worked out on the spot - because
"this is not callable" would leave the author looking for which brackets were meant.

**Brackets round a name are not this.** The grammar hands back what they held, so
`(helper)(count)` arrives as the plain name and is accepted, which
`tests/regression/keywords/bracketed_callee.py` is the other half of.

The expected diagnostics are checked in beside this file.
"""


def helper(value: int) -> int:
    """Answer the value it is given"""
    return value


def main() -> None:
    """Put seven things that are not functions in front of brackets"""
    count = 2
    print(1(count))
    print('text'(count))
    print(True(count))
    print([1, 2](count))
    print(helper(count)(count))
    print((count + 1)(count))
    print(None(count))


if __name__ == '__main__':
    main()
