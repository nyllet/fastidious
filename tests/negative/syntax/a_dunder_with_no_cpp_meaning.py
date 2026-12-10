"""A module dunder other than __name__

python's builtins module carries a handful of dunders - `__doc__`, `__spec__`,
`__package__` and others - and a program may read them like any name. Only `__name__`
has a c++ meaning here, the module's name being known while transpiling. Nothing in
the generated code declares the others:

    fastidious has no c++ meaning for '__doc__' yet
"""


def main() -> None:
    """Print the module's docstring"""
    print(__doc__)


if __name__ == '__main__':
    main()
