"""A nested function that calls itself

The lambda a nested function becomes cannot name itself while it is being declared.
c++23's explicit object parameter can: a lambda declared '[](this auto& self, int n)'
calls itself through 'self', and every call to it is written as it is in python.

Waiting for that; tests/negative/functions/nested_function_calling_itself.py is the
refusal it replaces.
"""


def triangle(size: int) -> int:
    """The sum of the numbers from one to the size"""

    def summed(rest: int) -> int:
        if rest < 1:
            return 0
        return rest + summed(rest - 1)

    return summed(size)


def main() -> None:
    """Sum two triangles"""
    print(triangle(1))
    print(triangle(10))


if __name__ == '__main__':
    main()
