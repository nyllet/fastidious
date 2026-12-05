"""A module level dunder may sit above the imports

PEP 8 says so explicitly - "module level dunders ... should be placed after the module
docstring but before any import statements" - and pylint's wrong-import-position
exempts them for that stated reason, in `pylint/checkers/imports.py`.

This is the one exception to the rule that an import must come before everything but
the docstring and comments; see tests/negative/imports/ for the rule itself.

**pylint also happens to allow an annotated assignment there**, which fastidious does
not. That one is not a rule but a gap: `compute_first_non_import_node` is registered
for Assign, Expr, If, Try, IfExp, Comprehension, AssignAttr, FunctionDef, ClassDef,
While and For, and there is no `visit_annassign` - so an `AnnAssign` is simply never
seen as the first non-import node. The dunder exception beside it is written out with
a PEP 8 citation. fastidious follows the documented exception and not the omission.
"""

__version__ = "1.0"

import sys


def main() -> None:
    """Print the version and stop"""
    print(__version__)
    sys.exit(0)


if __name__ == '__main__':
    main()
