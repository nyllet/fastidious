"""sys.argv compared against the empty str, which lowering rewrites into a call

`text != ""` is written as `!text.empty()`, so this file's one mention of `sys.argv`
ends up as the **callee** of a call that lowering invented - nothing in the python is
being called at all. A call that answers for its arguments and not for what it is
called on loses the question there, and main is written without the parameters the
body goes on to name.

**One mention is the point.** main carries one answer for its whole body, so the first
position that asks for `argv` declares it for every other mention in the file - and a
test with two would pass with the override for either of them missing.
"""

import sys


def main() -> None:
    """Ask whether the program's own name is empty"""
    if sys.argv[0] != "":
        print("the program has a name")


if __name__ == '__main__':
    main()
