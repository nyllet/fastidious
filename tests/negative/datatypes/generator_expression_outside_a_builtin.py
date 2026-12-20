"""A generator expression handed to anything but sum(), any(), all(), min(), max() or str.join()

Each of those becomes a c++ algorithm over what is walked. Anywhere else the generator
would have to be a value of its own, a std::generator or a view, which nothing lowers
yet: print() would write the object, and sorted() wants a container.
"""
import sys


def main() -> None:
    """Hand a generator to print() and to sorted()"""
    values: list[int] = [len(sys.argv), 2]
    print(value for value in values)
    print(sorted(value * 2 for value in values))


if __name__ == '__main__':
    main()
