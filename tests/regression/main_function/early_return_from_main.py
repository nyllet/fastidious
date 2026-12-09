"""A bare return that leaves main() early

`main()` is declared `-> None` in python and becomes `int main` in c++, where a bare
`return` does not compile - 'return-statement with no value, in function returning
int'. Inside main it is written `return 0`, which is what python's exit status is
when main returns normally.

tests/regression/keywords/bare_return.py covers a bare return everywhere else.
"""

import sys


def main() -> None:
    """Leave early unless an argument was given"""
    print("started")
    if len(sys.argv) == 1:
        print("nothing to do")
        return
    print("never reached by the test")


if __name__ == '__main__':
    main()
