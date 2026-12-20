"""New names given the values of a tuple written out

`width, height = len(sys.argv) + 15, 9` declares two names from two values, and what a
c++ programmer writes for that is two declarations:

    auto width = argc + 15;
    constexpr auto height = 9;

Each is the declaration the same assignment on a line of its own would get, a value
written out becoming a constant. Since the names are new, nothing on the right can
read them - reading one is refused, as in
tests/negative/datatypes/unpacking_reads_a_name_it_declares.py - so the declarations
mean the same as the one python statement. A comment stays with the last of them.
"""
import sys


def main() -> None:
    """Declare names two and three to a line"""
    width, height = len(sys.argv) + 15, 9
    print(width * height)
    label, scale, ratio = "area", len(sys.argv), 1.5  # three kinds
    print(label, scale * ratio)


if __name__ == '__main__':
    main()
