"""A tuple standing on its own as an operand of 'or'

An operand of `or` is asked what an `if` asks of its condition, so it is refused for the
reason tests/negative/datatypes/a_tuple_as_a_condition.py gives: a tuple's width is part
of its type, and whether it is empty is decided before the program runs.
"""

import sys


def main() -> None:
    """Ask a tuple whether it holds anything, beside a real question"""
    pair = (1, 2)
    if len(sys.argv) == 2 or pair:
        print('an argument, or a tuple holding something')


if __name__ == '__main__':
    main()
