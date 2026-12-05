"""A loop variable that says it is ignored, and is then read

The underscore is a claim about the name, so it is asked both ways round - exactly as
it is for a local and for a parameter. A name that says it is there to be ignored and
is then read has stopped meaning what it says, and the `[[maybe_unused]]` it makes the
generated loop carry would tell a c++ reader the same untruth.

**Neither linter objects**: pylint's dummy-variable convention only suppresses its own
warning, and a name is a name to python. So this is fastidious's own call, resting on
the argument that a marker which is not true is worse than no marker - the same ground
as `underscore_local_that_is_read.py` and `underscore_parameter_that_is_used.py`
beside it.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Walk a list with a name that claims to be ignored, then read it"""
    values = [1, 2, 3]
    for _item in values:
        print(_item)


if __name__ == '__main__':
    main()
