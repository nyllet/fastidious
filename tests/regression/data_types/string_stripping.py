"""strip, lstrip and rstrip

c++ has no member for any of these, so unlike `startswith` they cannot be renamed into
one. They go the way `sorted()` goes: lowering rewrites `text.strip()` into a call to
`fastidious::strip(text)`, and `usr/include/fastidious/str.hpp` travels with the
generated project. **A copy is the faithful shape rather than a compromise** - a str is
immutable in python too, so `strip()` returns a new one there as well.

What counts as whitespace is space, tab, newline, vertical tab, form feed, carriage
return and the four separators 0x1C to 0x1F, which is what python's `str.isspace()`
says for ASCII - the separators being the ones `std::isspace` leaves out. python also
strips the unicode whitespace characters; that difference is noted in str.hpp and
cannot show up in text a std::string holds one byte per character.

**Stripping a given set of characters - `text.strip('x')` - is refused**, as not
implemented rather than as wrong: see
tests/backlog/data_types/stripping_a_set_of_characters.py. It had to be refused
explicitly, because lowering passes only the string to `fastidious::strip` and would
otherwise have dropped the argument without a word.

The brackets around each result are what make the stripping visible; without them the
test would pass whether anything had been stripped or not.
"""

import sys


def framed(text: str) -> str:
    """Put a value between brackets, so that its edges can be seen"""
    return '[' + text + ']'


def main() -> None:
    """Strip a padded string three ways"""
    padded = '  \tspaced out\n  '
    print(framed(padded.strip()))
    print(framed(padded.lstrip()))
    print(framed(padded.rstrip()))
    print(framed('nothing to strip'.strip()))
    print(framed('   '.strip()))
    print(framed('\x1fseparated\x1c'.strip()))
    if len(sys.argv) == 99:  # never true, but not foldable either
        print(framed(padded.strip()))


if __name__ == '__main__':
    main()
