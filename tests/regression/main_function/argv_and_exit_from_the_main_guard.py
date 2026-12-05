"""sys.argv[0] read, and an exit code chosen, from the main guard

A module with no `def main()` has its `if __name__ == '__main__':` block become main's
body, so an element of `sys.argv` read there goes through the same `argv, argv + argc`
vector a function named main would build - and the exit code the block chooses is what
the program answers.

**`sys.argv[0]` is read and deliberately never printed.** It is the script's path in
python and the executable's path in the generated program, so the two can never print
the same text; asking only whether it holds anything is the half they agree on. The
difference itself is in README.md.

The three exit codes are all written out and only the last is taken, which is the point:
a path that is never run still has to compile, and `sys.exit` from a guard lowers to a
return rather than to a call.

Nothing here is a constant the c++ compiler could work out: a condition cppcheck can
fold is reported against the generated project as always true or always false, and that
fails the gate. Asking the question through a `-> bool` helper is what does NOT work -
cppcheck follows the call and folds the answer.
"""

import sys


if __name__ == '__main__':
    if len(sys.argv) != 1:
        print("this program takes no arguments")
        sys.exit(1)
    if not sys.argv[0]:
        sys.exit(2)
    print("the program knows its own name")
    sys.exit(0)
