"""with over a class that has no __enter__ or __exit__

**python rejects this too**, with `AttributeError: __enter__` - but not until the line
runs. fastidious says so before the program is built, once per missing method:

    'Plain' is used as a context manager but has no __enter__. python needs both
    __enter__ and __exit__ for a with statement

Without the rule the generated c++ would have been perfectly good - `{ Plain p; ... }`
compiles and runs - and would simply have done something python never does. That is the
silent kind of wrong, which is why the check is worth having even though c++ needs no
such methods.
"""


class Plain:
    """An ordinary class that manages nothing"""

    def __init__(self, name: str) -> None:
        """Remember the name"""
        self.name = name


def main() -> None:
    """Use an ordinary class as a context manager"""
    with Plain('not a manager') as plain:
        print(plain.name)


if __name__ == '__main__':
    main()
