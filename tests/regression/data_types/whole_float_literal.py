"""A float literal with nothing after the point is still a float

`1.0` and `1.` are floats in python, and the shortest text that reads back as that
same double is `1` - which c++ reads as an **int**. So a whole float has to carry its
kind into the declaration rather than its shortest text: `auto value = 1;` makes a whole
number of it, and everything downstream follows - the value divides as an integer, and a
format spec asking for a precision does not compile at all, c++ refusing one for an
integer type.

**Printing it is one of the two things that catch it.** python writes a whole float
as `1.0`, keeping it distinguishable from the int `1`, and the shortest text c++ has
for that double is `1` - so the value is written through the runtime header, which
puts the point back. A float the author NAMED through `# fastidious_type:` is left
alone, that value being an int to python as well; tests/regression/data_types/
integer_widths.py is the side of that.

The format spec is the other, and it catches what printing cannot: `{:.2f}` is a
compile error in the generated project unless the literal really is a double, so it
proves the declaration carried the kind rather than the text. The sum proves the kind
survives arithmetic.
"""


def main() -> None:
    """Declare whole floats and use them where only a double will do"""
    value = 1.0
    bare = 2.
    total = value + bare
    print(value)
    print(bare)
    print(total)
    print(f"{value:.2f}")
    print(f"{bare:.1f}")
    print(f"{total:.3f}")


if __name__ == '__main__':
    main()
