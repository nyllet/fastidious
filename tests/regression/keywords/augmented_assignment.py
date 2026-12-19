"""Augmented assignment

`total += value` is written as it stands in c++, which has the same operators with the
same meaning for numbers and for a str. It is checked as `total = total + value`
would be, which is why `/=` on an int is refused: it would make the int a float.

`-=`, `*=` and `/=` are written as they stand too, for a number. Where c++ spells the
operation differently - a str or a list repeated, a floor division - the target is
assigned what the operation answers, as in `line = fastidious::repeat(line, 3)`; `//=`
and `%=` are tests/regression/data_types/floor_division_and_modulo.py.
"""


class Counter:
    """Count what it is given"""

    def __init__(self) -> None:
        """Start at nothing"""
        self.count = 0

    def bump(self, by: int) -> None:
        """Add to the count"""
        self.count += by

    def twice(self) -> None:
        """Twice what it was"""
        self.count *= 2


def total_of(values: list[int]) -> int:
    """Add the values up, saying how far it has got"""
    total = 0
    for value in values:
        total += value
        print(total)
    return total


def main() -> None:
    """Add and take away numbers, a str and an attribute"""
    running = total_of([1, 2, 3])
    print(running)
    running -= 1
    print(running)
    ratio = 1.5
    ratio += running * 2
    print(ratio)
    ratio *= 3
    ratio /= 4
    print(ratio)
    greeting = "hello"
    greeting += " world"
    print(greeting)
    line = "-"
    line *= 3
    print(line)
    counter = Counter()
    counter.bump(3)
    counter.bump(4)
    counter.twice()
    print(counter.count)


if __name__ == '__main__':
    main()
