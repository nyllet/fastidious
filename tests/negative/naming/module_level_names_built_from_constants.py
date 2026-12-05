"""Module level names whose values are worked out from other constants

`module_level_name_in_lower_case.py` covers the plain case, where the value is written
into the file as a literal. These three are the rest of what counts as known at compile
time: another constant by name, that name negated, and arithmetic over it. A rule that
recognised only literals would accept all three, and the names would then promise a
variable where fastidious has none.

A bare name needs no further thought at module level, since there is nothing but
constants for it to refer to; a unary or binary expression is asked about its operands,
which is why `LIMIT + 2` is one and `len(LABEL) + 2` is not.

All three are reported together, the rule living in one pass. **pylint draws the same
line, calling each one C0103 invalid-name**, so this sits at the floor.

The expected diagnostics are checked in beside this file.
"""

LIMIT = 10
copied = LIMIT
negated = -LIMIT
total = LIMIT + 2


def main() -> None:
    """Print them"""
    print(copied)
    print(negated)
    print(total)


if __name__ == '__main__':
    main()
