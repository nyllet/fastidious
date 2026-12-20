"""A list comprehension walking a range with a step

A for loop counts in steps, but a comprehension walks the range as a view, and the view
that takes steps, std::views::stride, is not relied on yet.
"""
import sys


def main() -> None:
    """Count in twos"""
    print([index * 3 for index in range(0, len(sys.argv) + 6, 2)])


if __name__ == '__main__':
    main()
