"""A comparison both of whose sides become str literals while transpiling.

`"a" + "b"` is joined into one literal here, because a const char[] has no
operator+ - so the comparison beside it has a literal on either side even
though the author wrote an expression. Both are known, so the answer is
written where the comparison was and nothing is left to compare when the
program runs.

That is also what settles the other question: two literals compared would be
two addresses, which says where the linker put them rather than what they
spell, and gcc refuses it outright.

The answers are read back through a value only a run can supply, because a
bool prints as True in python and as 1 here, and because a comparison c++
can work out for itself is a condition cppcheck folds away.
"""

import sys


def main() -> None:
    """Compare joined literals, and let the run decide which line is printed."""
    joined = "a" + "b" == "ab"
    apart = "a" == "a" + "b"
    unknown = len(sys.argv) == 99
    if joined == unknown:
        print("joined is false")
    else:
        print("joined is true")
    if apart == unknown:
        print("apart is false")
    else:
        print("apart is true")


if __name__ == "__main__":
    main()
