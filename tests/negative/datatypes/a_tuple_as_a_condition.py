"""A tuple standing on its own as a condition

**python accepts this** - an empty tuple is false and any other is true, the same rule
every container follows there. fastidious refuses it, and the reason is that the answer
is not a question at all:

    a tuple cannot stand on its own as an if condition. Its width is fixed, so the
    answer is the same every time the program runs - ask about what it holds instead

A tuple's width is part of its type, so `if pair:` is decided before the program runs.
Generating the constant would also fail the project's own gate: cppcheck runs over the
generated c++ with `--enable=all` and reports `knownConditionTrueFalse` for exactly
this shape.

A str, list, set or dict as a condition is a real question and does work - see
tests/regression/data_types/truthiness.py. `std::tuple` also has no `empty()` to ask,
which is the other half of why a tuple could not take the same road.
"""


def main() -> None:
    """Ask a tuple whether it holds anything"""
    pair = (1, 2)
    if pair:
        print('the tuple holds something')


if __name__ == '__main__':
    main()
