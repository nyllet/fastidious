"""Verify the staticmethod decorator"""

class MathUtils:
    """Utility class for integer aritmethics"""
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
