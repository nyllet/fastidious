"""Verify that a method which never uses 'self' is rejected

A method that does not touch the instance is a function that happens to be written
inside a class. c++ says so out loud: the member function this would generate draws
cppcheck's `functionStatic`, 'can be static', and `tools/pre-commit.sh` runs cppcheck
over every generated project with `--error-exitcode=1` - so accepting this would mean
emitting c++ that the project's own gate refuses.

mypy says nothing about this and pylint's `no-self-use` is an extension (`R6301`) the
gate does not load - which decides nothing. **The linters are a floor**: what they
reject, fastidious rejects; what they accept, fastidious may accept if the c++ is worth
having. Here it is not.

A dunder is exempt, since `__init__` becomes a constructor and `__exit__` a
destructor, and neither can be static whatever it touches.

The expected diagnostic is checked in beside this file.
"""


class MathUtils:
    """Maths helpers"""

    def add(self, a: int, b: int) -> int:
        """Add two numbers and return the result"""
        return a + b


def main() -> None:
    """Call the method on an instance"""
    helper = MathUtils()
    print(helper.add(5, 3))


if __name__ == '__main__':
    main()
