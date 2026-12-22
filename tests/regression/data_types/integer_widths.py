"""Asking for a particular c++ arithmetic type

python has one `int` and one `float`; c++ has a family of each, and only the author
knows which one a value needs. A `# fastidious_type:` comment is how to say so:

    count = 0  # fastidious_type: unsigned long      unsigned long count = 0;

**The hint is spelled exactly as c++ spells the type** - `unsigned int`, not
`unsigned integer`, or `unsigned` alone, which c++ reads as an `unsigned int` and so
does fastidious: the two compare with a plain `==`. The kind stays `Int` (or `Float`) in every other respect, so
arithmetic and formatting are unaffected - only the declaration changes. **The
directive is dropped from the generated c++**: it is spent once read, and the type it
asked for is in the declaration where a c++ reader would look for it.

It wins over an annotation where both are given, because python's `int` cannot say
*which* c++ integer is meant and that is the whole point of the comment.

The deprecated python spelling `# type: int` is refused, and points at an annotation
rather than at this comment - the two say different things, and only this one can name
a c++ type. See tests/negative/type_hints/old_style_type_hint.py.

None of that is visible in what the program prints - every width here prints the same
digits python does, which is what lets this be a regression test at all - so the
declarations and the dropped directives are pinned in `integer_widths.expected-cpp`
and the gate diffs them.

**What no width can fix is a sum that does not fit.** Every value here fits the type it
is declared as; the moment one does not, nothing while transpiling can see it:

    edge: int = 2147483647
    print(edge + edge)          python 4294967294, generated -2

That is the fixed-width difference itself rather than a rule waiting to be written, and
README lists it among the differences from python. Worth knowing precisely: signed
overflow is **undefined behaviour** in c++ rather than a defined wrap, so -2 is what one
compiler at one optimisation level happened to print and not a value to rely on.
Catching it would mean a check on every arithmetic operation, which costs what
generating plain c++ is for, or arbitrary precision integers, which is a different
language.

The values are small enough to fit a `short`, the narrowest here, and whole enough that
a `double` prints the same digits a python int does - so both sides print the same
text. The `char` family is the one exception and lives in tests/extensions, c++
printing a char as a character where python prints a number.
"""

import sys


def main() -> None:
    """Declare a value of every arithmetic type fastidious understands"""
    given = len(sys.argv)  # 1, but not a constant cppcheck can fold away
    a = given  # fastidious_type: short
    b = given + 1  # fastidious_type: unsigned short
    c = given + 2  # fastidious_type: long
    d = given + 3  # fastidious_type: long long
    e = given + 4  # fastidious_type: unsigned int
    f = given + 5  # fastidious_type: unsigned long
    g = given + 6  # fastidious_type: unsigned long long
    h = given + 7  # fastidious_type: int
    i = given + 8  # fastidious_type: float
    j = given + 9  # fastidious_type: double
    k = given + 10  # fastidious_type: long double
    m = given * 5  # fastidious_type: unsigned
    print(a)
    print(b)
    print(c)
    print(d)
    print(e)
    print(f)
    print(g)
    print(h)
    print(i)
    print(j)
    print(k)
    print(m)
    if m == e:
        print("an unsigned is an unsigned int")
    total: int = a + b + c + d + e + f + g + h + m
    print(total)


if __name__ == '__main__':
    main()
