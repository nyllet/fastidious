"""A comparison between a wide constant and one that fits an int.

Both sides are known while transpiling and the answer is the same in both
languages, so the answer is what is written. Left as it was written, the
narrow side is an int expression whose range cannot reach the wide value,
which gcc reports as a comparison that is always false.

The declaration is the subject here rather than the printing, so the
generated c++ is pinned beside this file.
"""

import sys

XI = 542200000030 == -771100 * 76


def main() -> None:
    """Compare the constant against something only a run can answer."""
    asked = len(sys.argv) == 99
    if XI == asked:
        print("the constant is false, as python says")
    else:
        print("the constant is true")


if __name__ == "__main__":
    main()
