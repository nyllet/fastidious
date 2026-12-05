"""A function that leaves through sys.exit instead of answering

`sys.exit` never comes back - python raises SystemExit, and c++ declares `std::exit`
`[[noreturn]]` - so a path that reaches one owes the function no value. That is what
lets `picked` below end without a return, and **mypy says the same**, `sys.exit` being
annotated `NoReturn`.

`return sys.exit(4)` is the other spelling and means exactly that: the `return` has
nothing to carry, so it is dropped while lowering and what is written is the call
standing on a line of its own. Inside main that same call is a bare `return`, main's
own answer being the exit code, so one lowering serves both places.

**What this catches**: printing cannot see any of it. Both functions are asked with a
count that is there, so neither exit is taken while this runs, and the subject is that
the generated c++ compiles at all - `return std::exit(4)` is *void value not ignored as
it ought to be*, and a path leaving a function with no value is `-Werror=return-type`.

Both conditions are asked of the argument count, and `refused` answers either way,
because cppcheck folds a condition it can work out and `pre-commit.sh` runs it over
every generated project.
"""

import sys


def picked(count: int) -> int:
    """Answer the count, or leave without answering at all."""
    if count != 0:
        return count
    sys.exit(3)


def refused(count: int) -> bool:
    """Answer whether there is exactly one, or leave through the exit."""
    if count == 0:
        return sys.exit(4)
    return count == 1


def main() -> None:
    """Ask both of them, with a count that is there."""
    print(picked(len(sys.argv)))
    if refused(len(sys.argv)):
        print("exactly one")


if __name__ == '__main__':
    main()
