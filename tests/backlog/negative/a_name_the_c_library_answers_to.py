"""A function named after one in the C library, silently taken over by it

Accepted, compiled, run - and it does something else. Measured:

    python      dropped a label
                dropped another label
    generated   dropped another label

**The first call never reached the function above it.** `<cstdio>` declares
`remove(const char*)` at global scope, `<iostream>` supplies it transitively, and a
string literal matches that parameter exactly where reaching the program's own function
needs a user defined conversion - so the C library wins outright and nothing warns. The
second call passes a `std::string`, which only the program's own function can take.

    remove("a label");                 the C library's, and it tried to delete a file
    remove(std::string(held));         the program's own

This file deletes nothing, and that is deliberate rather than lucky: a label with a
space in it is not a path anything has. One character is all that stands between this
and `remove('/etc/passwd')`, which prints in python and deletes in the generated c++.

python, mypy --strict and pylint are all content - 10.00/10 - so this is fastidious's
own call. It is the worst shape this project knows, and it is a **family** rather than
one name: every C library function a generated program can reach is a candidate,
`rename`, `system`, `link` and `kill` among them, and the argument need only convert.

tests/regression/files/own_remove_is_not_os_remove.py is written around this: its
argument is held in a name rather than written as a literal, precisely so that the call
reaches the program's own function and the test asks what it means to ask.

**a generated name has to be one nothing else already answers to.**
The fix is to put what a module declares into a namespace of its
own, which settles the reserved identifier beside this one as well - or, far narrower, to
refuse a declared name that matches a C library function. The namespace is the real
answer and is the larger piece of work.
"""


def remove(label: str) -> None:
    """Say what was dropped"""
    print('dropped ' + label)


def main() -> None:
    """Call it with a literal, and again through a name"""
    remove('a label')
    held = 'another label'
    remove(held)


if __name__ == '__main__':
    main()
