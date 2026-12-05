"""A parameter that says it is ignored, and is then used

A leading underscore is a claim about the name: *nothing here uses this*. It is what
lets `parameter_nothing_uses.py`'s rule be answered rather than merely obeyed, and it is
what makes fastidious generate `[[maybe_unused]]` for the parameter. Using it anyway
makes the claim false, and leaves a c++ reader with an attribute that says a parameter
may be unused when it demonstrably is not.

**Neither linter objects**: pylint's underscore convention only suppresses its own
unused-argument warning and never checks the other way round, and mypy has nothing to
say. So this is one of the places fastidious is stricter, on the same argument that
refuses `return None` from a function declared `-> None` - the code should mean what it
says.

The rule is asked both ways round, which is what keeps the name honest as a function
grows: a parameter written `_name` because nothing needed it, and later used, says so
here rather than quietly drifting.

The expected diagnostic is checked in beside this file.
"""


def greet(_name: str) -> None:
    """Greet them after all, despite the name"""
    print(_name)


def main() -> None:
    """Call it"""
    greet("world")


if __name__ == '__main__':
    main()
