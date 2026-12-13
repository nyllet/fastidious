"""Verify that two lists are not ordered yet

python orders two lists element by element, as std::vector's operator< does, so the
two would agree. fastidious orders numbers and strs, and nothing holding them yet.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Order two lists"""
    first = [1, 2]
    second = [1, 3]
    if first < second:
        print("first comes first")


if __name__ == '__main__':
    main()
