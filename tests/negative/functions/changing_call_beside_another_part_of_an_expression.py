"""Changing something where the order would decide the answer

python works an expression out left to right. c++ fixes that order for a stream of '<<'
and for a braced list, and leaves it to the compiler for an operator's operands and for
a call's arguments - so a call that changes something can agree with python or not, and
which compiler built the program is what decides. There is no one answer to write down
as a difference between the two languages, which is why this is refused rather than
documented.

A pop is one shape of it and has a test of its own. The three here are the others: a
method that writes the instance it was called on, a function that changes the container
it was handed, and a read of that container standing beside such a call.

**python and both linters are content with every line below**, so this is fastidious's
own call, and it is the one a silent wrong answer always gets.

The last line is why the question is asked only once the whole module has been walked:
what a function changes is written onto its symbol as its body is walked, and 'shorten'
sits below the call that uses it, so at the call there is nothing on the symbol yet.
Moving that body above the call must not change what is reported.

The expected diagnostics are checked in beside this file.
"""


class Counter:
    """Counts how many times it has been asked"""

    def __init__(self) -> None:
        """Start at nothing"""
        self.seen = 0

    def bump(self) -> int:
        """Count one more and answer the new total"""
        self.seen = self.seen + 1
        return self.seen


def collect(first: int, second: int) -> int:
    """Answer the pair as one number"""
    return first * 100 + second


def take(values: list[int]) -> int:
    """Take the last element away and answer it"""
    return values.pop()


def main() -> None:
    """Change something beside another part of one expression"""
    counted = Counter()
    print(collect(counted.bump(), counted.bump()))
    values = [1, 2, 3, 4]
    print(take(values) + take(values))
    print(collect(len(values), shorten(values)))


def shorten(values: list[int]) -> int:
    """Answer the length after taking one away"""
    values.pop()
    return len(values)


if __name__ == '__main__':
    main()
