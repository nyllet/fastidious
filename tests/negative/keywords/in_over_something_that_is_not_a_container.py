"""`in` asked of a file and of a function that returns nothing

fastidious understands `in` for a dict, a set, a list and a str, each of which c++
answers with a one-expression call. Anything else is refused by name, and the two here
are the ones that reach `describe()` in include/builtin_types.hpp for kinds no other
test prints - `file` and `None`.

The expected text is checked in beside this file as `.expected-error`, so the wording is
asserted rather than merely reached.

**The two differ in how python sees them**, which is worth knowing before reading this
as one rule:

- `'x' in handle` **python accepts**, because a file is iterable and `in` falls back to
  walking it - so this is a place fastidious is deliberately stricter. Reading a whole
  file to answer a membership question is not something c++ writes as `in`.
- `'x' in nothing()` **python rejects too**, with `TypeError: argument of type
  'NoneType' is not iterable`, and mypy reports an unsupported operand.

Both diagnostics come from TypeInferenceVisitor rather than SemanticValidator, because
the kind of a with-variable is not known until the pass that assigns it one.
"""


def nothing() -> None:
    """Do something and return nothing at all"""
    print("working")


def main() -> None:
    """Ask 'in' of two things that are not containers"""
    with open("/etc/hostname", "r", encoding="utf-8") as handle:
        if "x" in handle:
            print("found it in the file")
    if "x" in nothing():
        print("found it in nothing")


if __name__ == '__main__':
    main()
