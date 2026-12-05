"""An assignment into a container that was never declared

`nosuch["beta"] = 4` names nothing. **python raises NameError, mypy reports it as
name-defined and pylint says E0602 undefined-variable**, scoring the file 0.00/10, so
this is the floor.

c++ could be given a declaration and made to compile. What says not to is that python
would not run the program at all.

**Only the assignment is reported, where mypy names both lines**: an assignment's target
enters the symbol table as the statement is parsed, so the `print` below it finds
`nosuch` declared.

`tests/regression/data_types/subscript_on_the_left.py` is the accepting side, where the
container exists and only the key is new.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Assign into a dict that does not exist"""
    nosuch["beta"] = 4
    print(nosuch)


if __name__ == '__main__':
    main()
