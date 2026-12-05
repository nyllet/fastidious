"""Join string literals with +

python answers one str. c++ has no `operator+` for two `const char[]`, so writing the
addition through would not compile - lowering joins the pair instead and leaves a single
literal, which is what lets the name be declared `constexpr std::string_view`: a local
bound once to written-out text never changes, and `main.expected-cpp` holds that shape.

A literal added to a *name* keeps its `+`, and `print("head-" + name)` is streamed as
two pieces rather than joined - a view goes to std::cout as it stands, so nothing is
copied to print it.

The operands are lowered before the join is considered, so a chain folds whole rather
than one pair deep. The join is textual and happens before any escaping, so an escape
sequence meeting the seam survives it.

A literal added to a *name* is left alone: `std::string + const char*` is an operator
c++ has, so there is nothing to fold there.

**Printing proves none of this**: a join done while transpiling and one done at runtime
put the same text on stdout. `adding_two_string_literals.expected-cpp` is what shows
the single literal that is left, and that `'a' + 'b' + 'c'` folded whole rather than
one pair deep.
"""


def main() -> None:
    """Join literals several ways and print what comes out"""
    where = '/etc/' + 'passwd'
    print(where)
    three = 'a' + 'b' + 'c'
    print(three)
    across = 'first\n' + 'second'
    print(across)
    name = 'tail'
    print('head-' + name)


if __name__ == '__main__':
    main()
