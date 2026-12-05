"""An attribute hung off a function reached through a module

`sys.exit` is a function. python raises `AttributeError: 'builtin_function_or_method'
object has no attribute 'exit'` for an attribute of one, and mypy refuses it while
reading, so this sits at the floor rather than being fastidious's own stricter call.

It matters more than that makes it sound. Lowering rewrites `sys.exit` into what the
function means in c++ - inside main that is a `return` - so an attribute hung off it is
left with nothing on its left at all, and the generated line reads `return .exit(0);`.
Accepted python producing c++ that cannot compile is the worst of the three ways to be
wrong, because the complaint arrives from a language the author did not write.
"""

import sys


def main() -> None:
    """Reach for an attribute that a function does not have"""
    sys.exit.exit(0)


if __name__ == '__main__':
    main()
