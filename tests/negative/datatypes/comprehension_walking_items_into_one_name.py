"""A comprehension walking a dict's items() with one name

python hands over each item as a tuple. c++ hands over the entry fastidious::dict keeps,
which is no tuple, so only unpacking it into a key and a value is understood so far.
"""
import sys


def main() -> None:
    """Count the parts of each item"""
    ages = {"ann": len(sys.argv)}
    print([len(item) for item in ages.items()])


if __name__ == '__main__':
    main()
