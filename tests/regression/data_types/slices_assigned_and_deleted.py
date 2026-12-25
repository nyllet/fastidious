"""Slices of a list assigned to and deleted

`del xs[a:b]` is `fastidious::erase_slice` and `xs[a:b] = ys` is
`fastidious::assign_slice`, each clamping its bounds as python does. An empty list
put in place of a slice is the slice erased, and `del xs[:]` is `xs.clear()`, which
is what c++ calls emptying a list. Without a step, the values may
be more or fewer than the elements they replace; with one, they have to be as many,
and python's ValueError is thrown in its words where they are not.

The values are copied before the list changes, as python copies them, so a list
can be given to a slice of itself. An empty list is told its type by the list the
slice is of.

The loops compare every start, stop and step in a range around the ends with python.
"""
import sys


class Basket:
    """Holds a list it changes in place"""

    def __init__(self, count: int) -> None:
        """Fill it"""
        self.items = [count, count + 1, count + 2, count + 3, count + 4]

    def trim(self) -> None:
        """Take two off the front and replace the rest"""
        del self.items[:2]
        self.items[1:] = [8, 9]

    def grow(self) -> None:
        """Put a value past the end, where a slice of nothing is"""
        self.items[len(self.items):] = [10]


def changed(start: int, stop: int, step: int) -> None:
    """Delete one slice, and assign to it as many values as it holds"""
    deleted = [1, 2, 3, 4, 5]
    del deleted[start:stop:step]
    replaced = [1, 2, 3, 4, 5]
    replaced[start:stop:step] = [0] * len(replaced[start:stop:step])
    print(start, stop, step, deleted, replaced)


def sweep() -> None:
    """Every start, stop and step in a range around the ends"""
    for start in range(-6, 7):
        for stop in range(-6, 7):
            for step in [-2, -1, 1, 2]:
                changed(start, stop, step)
            grown = [1, 2, 3, 4, 5]
            grown[start:stop] = [8, 9]
            print(start, stop, grown)


def main() -> None:
    """Change slices in every shape"""
    count = len(sys.argv)
    numbers = [count, count + 1, count + 2, count + 3, count + 4]
    numbers[1:3] = [7, 8, 9]
    numbers[count:count] = [0]
    numbers[-2:] = []
    print(numbers)
    numbers[1:2] = numbers
    print(numbers)
    numbers[::2] = [5, 5, 5, 5, 5]
    numbers[::-3] = [6, 6, 6]
    del numbers[::3]
    print(numbers)
    del numbers[1:]
    print(numbers)
    del numbers[:]
    print(numbers)
    halves = [1.5, 2.5]
    halves[:1] = [3, 4]
    words = ['a', 'b', 'c']
    words[0:5:1] = ['z']
    print(halves, words)
    basket = Basket(count)
    basket.trim()
    basket.grow()
    print(basket.items)
    try:
        words[::count + 1] = ['q', 'r']
    except ValueError as error:
        print(error)
    sweep()


if __name__ == '__main__':
    main()
