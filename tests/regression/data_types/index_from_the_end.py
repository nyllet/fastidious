"""An index counted from the end

`values[-1]` is the last element in python and the ordinary way to ask for it. c++
counts forwards only, and `at()` turns a negative index into an enormous unsigned one,
so a written-out negative index is handed to `fastidious::at`, which knows the size.

**Only a written-out one, and the computed case is open.** A computed index that turns
out negative asks `at()` directly and throws, because nothing while transpiling can tell
that it will be negative:

    step = 0 - 1        a computed -1
    values[step]        python answers 3; the generated program throws, exit 134

The way in is the helper that already exists - a subscript whose index is not a
written-out non-negative literal could go through `fastidious::at` too - and what that
costs is idiom, `values.at(i)` reading better than `fastidious::at(values, i)`. So it is
a trade rather than a gap, and the difference is documented under element access in
README.

`-0` is not counted from the end in either language - python reads it as `0` - so it
takes the ordinary path, and this file checks that it still answers the first element
rather than the last.

**A dict is left alone, and that is the distinction worth having**: `scores[-1]` asks
for the key `-1`, not for a position, so rewriting it would look up something the
program never mentioned. The dict below is keyed by negative numbers for that reason.

An index that is still out of range after counting back throws, as python raises
IndexError - the exit codes differ, 1 against 134, because an exception escaping main
aborts rather than being caught, which
`tests/regression/files/with_open.py` carries.

The list is built from the argument count so that no condition here is one cppcheck
folds into always true over the generated project.
"""

import sys


def main() -> None:
    """Read from the end of a list, a str and a dict that only looks like one"""
    values = [10, 20, 30, len(sys.argv)]
    print(values[-1])
    print(values[-2])
    print(values[-0])
    print(values[0])

    text = "abcd"
    print(text[-1])
    print(text[-3])

    words = ["alpha", "beta", "gamma"]
    print(words[-1])

    scores = {-1: "minus one", 1: "plus one"}
    print(scores[-1])


if __name__ == '__main__':
    main()
