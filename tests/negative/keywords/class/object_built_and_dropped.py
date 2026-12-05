"""Verify that a constructor call on a line of its own is refused

The object is built and nothing holds it, so c++ destroys it at the end of that very
statement - whatever the constructor set up is gone before the next line runs.
cppcheck says so of the generated code, unusedScopedObject, and `pre-commit.sh` runs
cppcheck over every generated project. There is no way to write it that survives:
binding the object with 'auto' draws -Werror=unused-but-set-variable instead.

**python runs this and both linters are content with it** - mypy --strict is clean and
pylint scores it 10.00/10 - so this is a place fastidious is deliberately stricter, on
the c++ argument rather than on a linter's say-so. Naming the object '_greeter' - the
spelling that says it is there to be ignored - is accepted, and that is the only thing
wrong with this file.

The expected diagnostic is checked in beside this file.
"""


class Greeter:
    """Greet on the way in"""

    def __init__(self, who: str) -> None:
        """Say hello"""
        print("hello " + who)


def main() -> None:
    """Build a greeter and keep nothing"""
    Greeter("world")


if __name__ == '__main__':
    main()
