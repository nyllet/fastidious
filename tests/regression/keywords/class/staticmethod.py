"""Verify that '@staticmethod' becomes a static member function

A method takes the instance it is called on, and '@staticmethod' is how python says
this one does not. c++ spells that a static member function: declared `static` in the
class, reached through the class name, and called with no object at either end.

**Printing proves none of it** - an ordinary method called on an object answers the
same two numbers - so what this test rests on is the build. Without the `static` the
call does not compile; with a second `static` on the definition written outside the
class it does not compile either; and a static member function cannot be `const`,
which is what every other method that writes nothing of its instance is given.

It also stands two refusals down, and each would otherwise turn this file away: a
method is required to take 'self' and to use it, and a method called on the class
rather than on an object is refused because python's unbound form leaves 'self' with
nothing to bind to. Neither is about a static method, which has no instance at all.
"""

class MathUtils:
    """Utility class for integer arithmetic"""
    @staticmethod
    def add(a: int, b: int) -> int:
        """Add two numbers and return the result."""
        return a + b

    @staticmethod
    def multiply(a: int, b: int) -> int:
        """Multiply two numbers and return the result."""
        return a * b

def main() -> None:
    """Call the static methods without creating an instance of MathUtils"""
    result_add = MathUtils.add(5, 3)
    result_multiply = MathUtils.multiply(5, 3)

    print(f"5 + 3 = {result_add}")        # Output: 5 + 3 = 8
    print(f"5 * 3 = {result_multiply}")    # Output: 5 * 3 = 15

if __name__ == '__main__':
    main()
