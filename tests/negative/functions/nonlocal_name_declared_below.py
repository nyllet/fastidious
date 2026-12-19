"""Verify that a nonlocal name declared below the nested function is refused

python looks the name up when the call is made, so it is enough for the function around
to bind it anywhere. The lambda a nested function becomes captures it where it is
declared, and c++ can only capture a name declared above.

The expected diagnostic is checked in beside this file.
"""


def counted(count: int) -> int:
    """Set a name the function binds only below the nested one"""

    def reset() -> None:
        nonlocal total
        total = 0

    total = count
    reset()
    return total


def main() -> None:
    """Print the count, reset"""
    print(counted(3))


if __name__ == '__main__':
    main()
