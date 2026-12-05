"""abs() of a number

`abs` has an exact c++ spelling: `std::abs` answers 2 for -2 and 2.5 for -2.5, byte for
byte what python answers. Nothing has to be decided here, only written.

What it waits for: lowering recognising the call the way it recognises `len`, the name
carrying its header through `ir::NameExpr::setRuntimeHeader()` - `<cstdlib>` for a whole
number and `<cmath>` for a float - and the call answering its argument's own type.

**The header is the half that is easy to miss.** A generated program that prints reaches
`abs` through `<iostream>` without asking for it, so the name would compile here and fail
on a standard library that does not pass it along. A name that works by accident is not
a name fastidious supports.
"""


def main() -> None:
    """Print the size of two numbers, sign ignored"""
    print(abs(-2))
    print(abs(-2.5))


if __name__ == '__main__':
    main()
