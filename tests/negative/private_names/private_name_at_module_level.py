"""Rejected: two leading underscores on a module level name

A module is not a class, so there is nothing for the underscores to ask privacy from,
and python does no mangling here either.

**The refusal is provisional**: mypy and pylint are both content - 10.00/10 - so the
floor does not ask for it.

The shape a future fastidious could take: strip the name to `VERSION` exactly as the
class path already does through `generatedNameFor`, and emit it inside an **anonymous
namespace**, which is what python's "private to the module" convention means and what
c++ spells as internal linkage.

**One thing has to come with it.** The check that stops `__pin` and `pin` becoming one
member is guarded by `isClass`, so a module holding both `__VERSION` and `VERSION` would
have them silently collapse into one constant - the same silent wrong answer the class
rule exists to prevent, one scope up. Extending that check is part of the work rather
than a follow-up.
"""
__VERSION = "1.0"

def main() -> None:
    """show the version"""
    print(__VERSION)

if __name__ == '__main__':
    main()
