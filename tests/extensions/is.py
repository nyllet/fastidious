"""fastidious asks a different question than python does for `is`

python's `is` asks whether two names denote the same object. Under value semantics the
faithful c++ question is `&a == &b`, so **two distinct variables are never the same
object here** however equal they are. python often answers True for the same values,
because it reuses one object for small integers and for short string literals - which
is an implementation detail CPython does not promise, and which `is` warns about when
either side is written out.

Both kinds are here because a reader meets them differently. The ints are the classic
case. The strs are the one worth checking since a str constant is a
`constexpr std::string_view`: two views over the same characters are still two objects
at two addresses, so the answer is False there as well.

**python prints something else**, so it cannot supply the expected output and it is
checked in. `==` is what asks whether two strs hold the same text, in both languages,
and is what a program should use.

The last comparison goes through a value the command line decides, because cppcheck -
which the suite runs over every generated project - folds a condition it can answer by
reading the program, and two views over one literal are such a condition.
"""

import sys


def main() -> None:
    """Compare equal values with is, two kinds"""
    a: int = 5
    b: int = 5
    if a is b:
        print("a is b")
    else:
        print("a is NOT b!")

    first = "hello"
    second = "hello"
    if first is second:
        print("first is second")
    else:
        print("first is NOT second!")

    wanted = "hello"
    if len(sys.argv) == 99:
        wanted = "nothing like it"
    print(first == wanted)


if __name__ == '__main__':
    main()
