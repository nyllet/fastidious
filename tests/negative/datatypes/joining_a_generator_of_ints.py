"""str.join() of a generator expression whose elements are not str

python raises TypeError at the first one, and mypy says it in the words used here.
"""
import sys


def main() -> None:
    """Join numbers"""
    values: list[int] = [len(sys.argv), 2]
    print(", ".join(value * 2 for value in values))


if __name__ == '__main__':
    main()
