"""Grouping a number with commas

`f"{1234567:,}"` answers '1,234,567'. python's ',' always groups with a comma, whatever
the machine it runs on is set to.

**c++'s 'L' is not it, and reading it as such would be a silent wrong answer**: 'L'
groups the way the locale says, and a process starts in the 'C' locale, which groups not
at all - measured, `std::format("{:L}", 1234567)` answers '1234567' where python answers
'1,234,567'.

What it waits for: a helper in `usr/include/fastidious/format.hpp` writing the
separators itself, the name it is reached by carrying that header through
`ir::NameExpr::setRuntimeHeader()`, and `include/format_spec.hpp` taking the ',' out so
the rest of the spec still reaches std::format - which is what the second line below
needs, the precision being ordinary.

python's '_' is the same feature with another separator, and is its own day.
"""


def main() -> None:
    """Group a whole number and a float"""
    count = 1234567
    ratio = 1234567.5
    print(f"{count:,}")
    print(f"{ratio:,.2f}")


if __name__ == '__main__':
    main()
