"""A while loop carries len(sys.argv) out of its body up to main's signature

`len(sys.argv)` lowers to the bare name `argc`, and `main()` declares
`int argc, char** argv` only when something in its body asks. A while has to answer
for the statements it holds as well as for its condition, and the statement list it
holds has to answer for each of them.

**The one mention of `sys.argv` in this file is the one being asked about**, which is
the whole design of it: `main()` carries a single answer for its whole body, so any
second mention anywhere would declare `argc` for this one and the file would pass with
the override gone. That is why there is a file per position rather than one file
holding them all - see `argv_from_anywhere_in_main.py`, which collects them and cannot
fail for that reason.

The loop ends because the argument count is never zero - the program's own name is
`sys.argv[0]` - so the first pass stores a non-zero value. Run with no arguments the
count is 1 in both languages.
"""

import sys


def main() -> None:
    """Read the argument count from inside a loop and nothing else"""
    done: int = 0
    while done == 0:
        done = len(sys.argv)
    print(done)


if __name__ == '__main__':
    main()
