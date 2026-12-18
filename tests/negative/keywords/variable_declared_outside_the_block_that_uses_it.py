"""Verify that a variable is declared in the block that uses it

fastidious gives a name the block it is written in, as c++ does, so 'message' could be
declared inside the if, beside its one use. The wording is cppcheck's, whose
variableScope says the same of a c++ variable. Each kind of block that runs at most
once is tried, and the diagnostic names the block it would move into.

**`repeated` is the boundary and is deliberately accepted**: moving a declaration into
a loop body builds its value on every turn, so a loop is never offered.

The expected diagnostics are checked in beside this file.
"""

import sys


def in_an_else(count: int) -> None:
    """Use it only when the if is not taken"""
    message = "else"
    if count > 5:
        print("many")
    else:
        print(message)


def in_an_elif(count: int) -> None:
    """Use it only on the second branch"""
    message = "elif"
    if count > 5:
        print("many")
    elif count > 2:
        print(message)


def in_a_with(path: str) -> None:
    """Use it only while the file is open"""
    message = "with"
    with open(path, encoding="utf-8") as handle:
        print(message, handle.readline())


def in_a_try() -> None:
    """Use it only in the body of a try"""
    message = "try"
    try:
        print(message)
    except ValueError:
        print("failed")


def in_an_except() -> None:
    """Use it only in a handler"""
    message = "except"
    try:
        print("trying")
    except ValueError:
        print(message)


def in_a_finally() -> None:
    """Use it only in the finally block"""
    message = "finally"
    try:
        print("trying")
    finally:
        print(message)


def repeated(count: int) -> None:
    """Use it only in a loop, which is not offered"""
    message = "while"
    while count > 0:
        print(message)
        count -= 1


def main() -> None:
    """The main function"""
    message = "hello"
    if len(sys.argv) < 5:
        print(message)
    in_an_else(len(sys.argv))
    in_an_elif(len(sys.argv))
    in_a_with(sys.argv[0])
    in_a_try()
    in_an_except()
    in_a_finally()
    repeated(len(sys.argv))


if __name__ == '__main__':
    main()
