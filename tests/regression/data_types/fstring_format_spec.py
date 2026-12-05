"""Verify that an f-string placeholder may carry a format spec

The text after the colon is passed through to std::format unchanged, because c++'s
format specification was modelled on python's and the two agree on
`[[fill]align][sign][#][0][width][.precision][type]`. Everything here is inside that
agreement, and a spec that is not is refused rather than left for std::format to reject
while compiling the generated project -
`tests/negative/datatypes/format_spec_that_does_not_suit_the_value.py` for one both
languages read and the value does not suit, and the four
`tests/backlog/data_types/format_spec_*.py` for what python spells and c++ has no
spelling for.

**A placeholder with no spec is converted even where it is streamed**, which is noise
rather than a defect:

    std::cout << std::to_string(count) << " without a spec still works";
    std::cout << count << " without a spec still works";       what it could be

`operator<<` formats an int, a double or a bool perfectly well, so the call buys nothing,
and it is the translated-python smell the generated code is meant to avoid.
`writeExpression` takes a `forConcatenation` flag and converts when it is set; the
f-string path sets it even where the pieces are streamed one by one, and that is the
thing to untangle. It affects ints, floats and bools alike, and it is correct and merely
ugly, which is why nothing here fails over it.

**A whole number formatted as a float is the one that needs work rather than
agreement.** python prints `3.00` for `f"{3:.2f}"`; c++ refuses a precision for an
integer type outright, so codegen makes the value the double the spec asks for. The
`count` lines below carry it, and an alignment and a base beside it - those the two
languages do spell the same way.
"""

def main() -> None:
    """Print the same values with a few different specs"""
    energy = 1.23456789012
    count = 42
    print(f"{energy:.9f}")
    print(f"{energy:.4f}")
    print(f"energy = {energy:.2f} joule")
    print(f"[{count:5}]")
    print(f"{count:05}")
    print(f"{count:.2f} is a whole number asked for as a float")
    print(f"{count:8.3f} with a width as well")
    print(f"{count:x} and {count:b} in other bases")
    print(f"[{energy:>12}]")
    print(f"{count} without a spec still works")

if __name__ == '__main__':
    main()
