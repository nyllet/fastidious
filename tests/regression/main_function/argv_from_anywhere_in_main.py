"""len(sys.argv) reaches main's signature from wherever it is written

`len(sys.argv)` lowers to the bare name `argc`, and `main()` declares
`int argc, char** argv` only when something in its body asks for it. Every node between
that name and the signature therefore has to carry the question up, through
`isUsingCommandLineArguments()`: a print, an expression statement, an if, a while, a for
and a counted for each answer for what they hold, and a statement list for its
statements.

**A node that cannot answer is not wrong until someone writes `len(sys.argv)` inside
it**, which is what makes the omission easy to miss. So this file writes it in every
position inside main that can hold an expression - and what that is worth is narrower
than it looks. `main()` carries one answer for its whole body, so the first position
that says yes declares `argc` for every other mention in the file, and a position whose
node has no override still compiles here on the strength of its neighbours.

**A missing override can only be caught by a program whose one mention of `sys.argv` is
in the position being asked about**, which is a file per position: the `argv_in_*` and
`argv_through_*` files beside this one are those, and they are what guards the chain.
`tools/neuter_matrix.sh` is what says so rather than anyone's word for it - it takes
each override away in turn and reports which files stop compiling, so a file that
guards nothing shows up as a file nothing breaks.

What is left for this file is the thing they cannot ask, every position standing in one
program, where a node that answers only for part of what it holds has something to get
wrong.

`sys.argv` is refused outside main by a rule of its own, which is what makes "inside
main" the whole of the question - see `negative/main_function/sysargv_outside_main.py`.
That also rules out a `return`, main being declared `-> None`.

A keyword argument is in the list because **there is no `ir::KeywordArgument`**: c++ has
no keyword arguments and codegen writes only the value, so lowering yields that value
directly and leaves no wrapper that could forget to forward anything.

**Twelve of the thirty nodes on that chain are exercised by no test at all**, which is
where the next missing override is free to hide. `tools/neuter_matrix.sh --all` is what
says which, by taking each override away in turn and reporting the nodes that break
nothing; reading the list out of the script rather than writing it down here is
deliberate, since it changes as files are added.

The code in those positions is believed right, and that is the point. `ir::UnaryExpr`
was in exactly that state until a fuzzer wrote `-len(sys.argv)`: the override was simply
absent, nothing said so, and eleven shapes generated c++ that would not build. Some of
the twelve are one shape rather than one piece of work each - the f-string trio is
`f"{len(sys.argv)}"`, and the set, tuple and dict literals are the container family
whose list sibling is covered already.

The count is compared against nothing. Run with no arguments it is 1 in both languages,
and what this test asks is that the generated c++ compiles and agrees.
"""

import sys


def take(count: int) -> None:
    """Take the count as an argument"""
    print(count)


def main() -> None:
    """Ask for the argument count from each kind of statement that can hold it"""
    print(len(sys.argv))
    take(len(sys.argv))
    take(count=len(sys.argv))

    counted: int = len(sys.argv)
    print(counted)

    if len(sys.argv) == 1:
        print("one argument")

    for index in range(len(sys.argv)):
        print(index)

    for index in range(2):
        print(index + len(sys.argv))

    done: int = 0
    while done == 0:
        print(len(sys.argv))
        done = len(sys.argv)


if __name__ == '__main__':
    main()
