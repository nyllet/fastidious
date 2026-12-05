"""len(sys.argv) standing as the subscript of another name

`len(sys.argv)` is lowered to the bare name `argc`, so this file's one mention of
`sys.argv` ends up hanging off a name that has nothing to do with it. A name that
answers only for itself loses the question there, and main is written with no `argc`
for the subscript to read.

**One mention is the point**, as it is for every file beside this one: main carries a
single answer for its whole body, so a second mention anywhere would declare `argc`
and let this one pass with its own override missing.
"""

import sys


def main() -> None:
    """Pick an element by how many arguments there were"""
    words = ["none", "one"]
    print(words[len(sys.argv)])


if __name__ == '__main__':
    main()
