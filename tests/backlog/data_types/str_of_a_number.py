"""Waiting for str() to be lowered to something c++ can spell

`'n=' + str(count)` is the ordinary python way to put a number into a sentence, and
fastidious refuses it: `str` is a builtin it has no c++ meaning for, so it says so
rather than writing the name into the generated source where nothing declares it.
python runs the program, mypy --strict is clean and pylint scores it 10.00/10, so the
limit is what fastidious can generate.

**This file is waiting for the feature, not for the refusal to be lifted.** The
refusal is what the first commit wants; what is missing is a lowering, and the day
there is one this file starts passing and moves to `tests/regression`.

The target already exists: `fastidious::to_string` in format.hpp is what a printed
container's elements go through, and a name lowering invents carries its own header.
A str argument wants passing through unchanged rather than wrapped.
"""


def main() -> None:
    """Put a number into a sentence"""
    count = 3
    print('n=' + str(count))


if __name__ == '__main__':
    main()
