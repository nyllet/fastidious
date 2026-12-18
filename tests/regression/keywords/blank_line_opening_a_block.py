"""A blank line as the first line of a block

python's tokenizer reports a blank line as an NL, and its parser never sees one, so a block
may start with any number of them - before its first statement, or before its docstring.
"""


class Counter:

    """Count up from zero"""

    def __init__(self) -> None:

        """Start at zero"""
        self.count = 0

    def step(self) -> None:
        """Count one more"""

        self.count += 1


def main() -> None:
    """Open every kind of block with a blank line"""
    counter = Counter()
    for _ in range(3):

        counter.step()
    while counter.count < 5:

        counter.step()
    if counter.count == 5:

        print("five")
    else:

        print("not five")
    try:

        print(counter.count)
    except ValueError:

        print("never")
    finally:

        print("done")


if __name__ == '__main__':
    main()
