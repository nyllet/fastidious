"""Verify that a bool is not compared with a number written out

A bool is False or True, 0 or 1, so 'flag < 2' has the same answer every run, which
gcc refuses (-Wbool-compare); 'flag == 1' asks what the bool says by itself.

The expected diagnostic is checked in beside this file.
"""
import sys


def main() -> None:
    """Compare a bool with two"""
    flag = len(sys.argv) == 1
    if flag < 2:
        print("smaller")


if __name__ == '__main__':
    main()
