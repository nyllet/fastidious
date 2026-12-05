"""Verify that calling staticmethod() is rejected even where the method is well formed

builtin_functions/staticmethod.py reaches this same call, but its methods take no
'self' and are refused for that before the call is reached. Here the method takes
'self' and uses it, and main() calls it through an instance, so the call to
staticmethod() is the only thing left wrong.

The expected diagnostic is checked in beside this file, because a non-zero exit on its
own would not say why it was refused.
"""


class MathUtils:
    """Maths helpers"""

    def __init__(self) -> None:
        """Start with no offset"""
        self.offset = 0

    def add(self, a: int, b: int) -> int:
        """Add two numbers and the offset"""
        return self.offset + a + b

    add = staticmethod(add)


def main() -> None:
    """Call the method through an instance"""
    maths = MathUtils()
    print(maths.add(5, 3))


if __name__ == '__main__':
    main()
