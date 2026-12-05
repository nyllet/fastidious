"""`__del__` written in a shape a destructor cannot have

`__del__` becomes `~Class()`, which **c++ calls with nothing and which has nowhere to
send an answer**. So the two things python lets an author write here are refused:

    def __del__(self, extra: int) -> int:

python itself calls `__del__` with only the object, so a second parameter is one
nothing would ever fill - **pylint refuses it as `E0302`, and says it in the words used
here**, counting past `self`. The return value python simply discards.

Neither is left to the c++ compiler, and the parameter is the sharper of the two: the
destructor branch in codegen writes `~Class()` and never looks at the parameter list,
so without this rule the parameter is **dropped in silence** and only a body that uses
it fails to build.

Both diagnostics are reported together: they are two questions about one declaration.

The expected diagnostics are checked in beside this file.
"""


class Wrong:
    """Hold a label"""

    def __init__(self, label: str) -> None:
        self.label = label

    def __del__(self, extra: int) -> int:
        """Answer something as the object ends"""
        print(self.label)
        return extra


def main() -> None:
    """Build one and read it"""
    wrong = Wrong('a label')
    print(wrong.label)


if __name__ == '__main__':
    main()
