"""set() over each kind of container there is a walk over.

A set has no reproducible order in either language - python hashes a str
differently from one process to the next - so the contents are read back
through sorted(). That is what makes this a regression test rather than an
extension: both sides print the same text every run.

The str is the case worth the file. python has no character type, so
set('hello') holds four shorter strs. A set of char would print them as
`[e, h, l, o]` where python writes `['e', 'h', 'l', 'o']` - which is the
silent half, and the reason the str does not take the same road as a list.
"""

import sys


def main() -> None:
    """Build a set from a list, a dict, a str and a value computed here."""
    values = [3, 1, 3, len(sys.argv)]
    print(sorted(set(values)))
    scores = {"beta": 2, "alpha": 1}
    print(sorted(set(scores)))
    print(sorted(set("hello")))
    print(len(set(sorted(values))))


if __name__ == "__main__":
    main()
