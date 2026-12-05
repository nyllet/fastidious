"""Splitting a str on a separator

`text.split(",")` answers a list of the pieces. c++ has no member for it, so it takes
the road `strip` already took: a helper in `usr/include/fastidious/str.hpp`, which is
where a str method c++ cannot spell belongs.

What it waits for: `fastidious::split(text, separator)` answering a
`std::vector<std::string>`, the name carrying `str.hpp` through
`ir::NameExpr::setRuntimeHeader()`, and the call typed `list[str]` so what it answers
can be walked and printed.

python's no-argument form splits on any run of whitespace and drops empty pieces, which
is a different function from splitting on a separator - so one of them is this file and
the other is its own day.
"""


def main() -> None:
    """Split a str and read the pieces back"""
    text = "alpha,beta,gamma"
    pieces = text.split(",")
    print(len(pieces))
    print(pieces[1])


if __name__ == '__main__':
    main()
