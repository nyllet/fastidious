"""A program that calls its own main

**c++ forbids it outright** - [basic.start.main] says a program may not use `main` -
and fastidious makes a function named `main` the entry point whether or not the
`__main__` guard is written, so a call to it is a call to that.

Left alone it generates c++ that does not compile, and the message depends on which
shape was written rather than on the rule: a plain self-call draws
`-Werror=infinite-recursion`, a conditional one `too few arguments to function
'int main(int, char**)'`, and a call from another function `'main' was not declared in
this scope`. Three stories for one rule, none of them about the python.

**The call inside the guard is the exception**, and this file keeps one to show it:
python needs it, and fastidious generates nothing for it, c++ having run main already.

**python and both linters accept all of this**: pylint scores it 10.00/10, mypy
--strict finds nothing, and running it recurses until `RecursionError`. So the argument
is the c++ one.

The expected diagnostics are checked in beside this file.
"""


def helper() -> None:
    """Call the entry point, which is not a thing that can be done"""
    main()


def main() -> None:
    """Call the helper, and then myself"""
    helper()
    main()


if __name__ == '__main__':
    main()
