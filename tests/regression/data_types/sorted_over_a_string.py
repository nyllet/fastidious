"""sorted() of a str answers a list of one-character strings

python has no character type: the elements of a str are shorter strs, so
`sorted("cba")` is `['a', 'b', 'c']` and prints with its quotes. Walking a
`std::string` in c++ yields `char`, and a vector of those prints as `[a, b, c]` - the
same order, quietly spelled differently.

**Printing the whole list is the only way to see it.** The order is identical either
way, so a test that compared element by element, or that only checked the length,
would pass while the two languages disagreed about what the elements are.

The literal below takes a second road to the same function: a c++ string literal is a
`const char[]`, which `fastidious::sorted` cannot take at all, so the literal is given
the `std::string` the python already means.
"""


def main() -> None:
    """Sort a str held in a name and one written out"""
    text = "cba"
    print(sorted(text))
    print(sorted("fed"))


if __name__ == '__main__':
    main()
