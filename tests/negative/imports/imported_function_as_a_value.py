"""A function imported from a module, written anywhere but in front of its arguments.

`from os import getenv` binds the name `getenv`, and a name bound that way is a
function exactly as a declared one is - it just carries the module it came from rather
than being written here. Standing on its own it reaches the generated c++ as a bare
`getenv`, which either names nothing or, worse, binds to C's `getenv` from <cstdlib>
and silently means something the author never wrote.

The sibling spelling, `os.getenv` reached through the module, is refused by its own
rule in tests/negative/imports/module_function_as_a_value.py. This is the same mistake
written the other way.

mypy is clean here and pylint objects only to the name's casing, having no reason to
mind: python passes functions around freely. The refusal is fastidious's own, on the
c++ it would otherwise have to write.
"""

from os import getenv

USER = getenv


def main() -> None:
    """Do nothing with it."""
    print("done")


if __name__ == '__main__':
    main()
