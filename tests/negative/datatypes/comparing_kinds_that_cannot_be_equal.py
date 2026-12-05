"""A comparison between kinds that can never be equal

python compares anything with anything and answers False. c++ needs an `operator==` for
the pair and has none between a `std::string` and an `int`, nor between a `std::vector`
and one - so the comparison is accepted python that generates c++ which does not
compile, and the complaint arrives from a language the author did not write.

mypy refuses both of these while reading, `Non-overlapping equality check`, so this is
not a place fastidious is stricter than its linters.

**The rule is about kinds, not about values, and that is a deliberate difference from
mypy.** mypy narrows a literal to a type of its own and so refuses `"a" == "b"` as
non-overlapping too; two str are a comparison fastidious answers perfectly well, and
refusing it would be a rule about constants wearing the clothes of a rule about types.
`1 == 1.5` and `True == 1` are accepted for the same reason: the kinds overlap.

Both shapes are reported at once, sharing a pass.
"""

import sys


def main() -> None:
    """Compare things that are not the same kind of thing"""
    text = sys.argv[0]
    values = [1, 2]
    print(text == 2)
    print(values == 1)


if __name__ == '__main__':
    main()
