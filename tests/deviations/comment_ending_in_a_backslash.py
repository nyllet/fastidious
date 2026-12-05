"""A comment ending in a backslash does not run on into the code below it.

A backslash at the end of a c++ '//' comment splices the line under it into the
comment, so the statement there is never compiled. python has no such rule - a comment
ends at the newline whatever is in it - so both comments here are ordinary python that
mypy and pylint are content with, and the generated c++ has to say the same thing
without swallowing a line.

A space after the backslash does not settle it: g++ and clang both warn on the
whitespace as well, and a generated project is built with -Werror. So the comment is
written as a block, which closes on its own line where a trailing backslash means
nothing. The pinned c++ beside this file is where that shape is checked - running the
program only shows that no line went missing, which is the half that would be silent.

It is a deviation rather than a regression test because it needs a comment standing on
a line of its own, and that is the one place fastidious's token stream differs from
CPython's: a comment is a statement here, so the line ends in NEWLINE where CPython
says NL. The leading and the trailing comment reach the output by different roads, so
both have to be asked - and only the leading one can be written standing alone.
"""


def main() -> None:
    """Print two lines, each one under or beside a comment ending in a backslash."""
    # a leading comment ending the way a windows path does: C:\
    print("the line under a leading comment")
    print("the line under a trailing one")  # and a trailing one: C:\
    print("the line after both")


if __name__ == "__main__":
    main()
