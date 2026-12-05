"""A value whose c++ type the author named is still an int or a float everywhere else

`# fastidious_type:` changes the spelling in the declaration and nothing else - the
kind carries on being `Int` or `Float`, so every rule that asks what kind a value is
has to go on getting the same answer it would for a plain one.

**`Type::operator==` is not that question.** It compares every member, the spelling
included, so

    type == BuiltinType::Float

is false for a value declared `# fastidious_type: double`. `is()` is the one that asks
the kind, and comparison against a bare kind is **deleted** so the wrong one cannot be
asked - see the comment on `operator==` in include/builtin_types.hpp.

Two conversions turn on the answer, and this file is what holds them:

    print(value)      ->  std::cout << value
    f"n={counted}"    ->  "n=" + counted

Without the first, a float prints six significant digits where python prints all of
them. Without the second, `const char* + unsigned long` is valid c++ that compiles with
no warning, prints `=`, and reads past the end of the literal for a larger value - a
silent wrong answer, which is the worst way for a transpiler to fail.

Every value here comes from `len(sys.argv)` so that nothing is a constant cppcheck can
fold away, and `precise()` exists so the float arrives through a call rather than as a
literal the declaration could have typed on its own.
"""

import sys


def precise(multiplier: int) -> float:
    """Return a value needing more than six significant digits to print"""
    return 1.234567890123 * multiplier


def main() -> None:
    """Print a named double, and concatenate a named integer into a string"""
    given = len(sys.argv)
    value = precise(given)  # fastidious_type: double
    counted = given  # fastidious_type: unsigned long
    label = f"n={counted}"
    print(value)
    print(label)


if __name__ == '__main__':
    main()
