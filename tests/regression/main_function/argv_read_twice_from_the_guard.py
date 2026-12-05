"""sys.argv read more than once in one main

The list is built once, at the top of main, and every read goes through that one
vector. Building it where it is read copies the whole of argv for each access - and
g++ 16 at -O2 then reports a `free-nonheap-object` inside the standard library for the
temporary, which the generated project's own `-Werror` makes fatal. clang builds the
same source without a word, so the code was right and the warning wrong; what mattered
is that a program like this one could not be built at all with that compiler.

**Two reads are the whole of it.** One read never tripped it - measured, both as an
assignment and inside a printed sum - so a test with a single mention of `sys.argv`
would pass with the vector built in either place.

`sys.argv[0]` is deliberately never read here: it is the script's path to python and
the executable's path to the generated program, so a test that printed it could not
agree with python whatever this rule does.
"""

import sys

if __name__ == '__main__':
    if len(sys.argv) != 2:
        print("this program takes one argument")
        sys.exit(1)
    word = sys.argv[1]
    print(word)
