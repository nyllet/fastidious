"""Verify that a method with no 'self' parameter is rejected

This is the shape staticmethod() is usually reached by: methods written without 'self'
and converted afterwards. **mypy refuses it first for the methods**, as `"self"
parameter missing for a non-static method`, and so does fastidious - both parameter
lists are reported before the call to staticmethod() is.

staticmethod_on_a_method_with_self.py is the same call made on a method fastidious
would otherwise accept, which leaves the builtin as the only thing wrong.

The expected diagnostics are checked in beside this file, all three of them.
"""

class MathUtils:
    """Utility class for integer aritmethics"""
    def add(a: int, b: int) -> int:
        """Add two numbers and return the result."""
        return a + b

    def multiply(a: int, b: int) -> int:
        """Multiply two numbers and return the result."""
        return a * b

    # Convert the methods to static methods
    add = staticmethod(add)
    multiply = staticmethod(multiply)

def main() -> None:
    """Call the static methods"""
    result_add = MathUtils.add(5, 3)
    result_multiply = MathUtils.multiply(5, 3)

    print(f"5 + 3 = {result_add}")        # Output: 5 + 3 = 8
    print(f"5 * 3 = {result_multiply}")    # Output: 5 * 3 = 15

if __name__ == '__main__':
    main()
