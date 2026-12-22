"""For loops and comprehensions counting what they walk with enumerate()

enumerate() is the list zipped with a count from where it starts, as
`std::views::zip(std::views::iota(0), fruits)`, and the two names it is walked into a
structured binding. c++23 has std::views::enumerate too, but it counts with the
range's difference type, which is wider than an int on most platforms, where every
other int here is an `int`; and it always counts from 0, where start= is an argument
of iota. zip() stops at the end of the list, so the count that never ends does not
matter.
"""
import sys


def loops(fruits: list[str], count: int) -> None:
    """Count from 0, from a start given by name, and from one worked out"""
    for index, fruit in enumerate(fruits):
        print(index, fruit)
    for place, fruit in enumerate(fruits, start=1):
        print(f"{place}. {fruit}")
    for place, fruit in enumerate(fruits, count + 9):
        print(place, fruit)
    total = 0
    for index, value in enumerate([5, 6, 7]):
        total = total + index * value
    print(total)


def comprehensions(fruits: list[str], count: int) -> None:
    """Count in a list, a dict and a generator expression"""
    print([f"{index}:{fruit}" for index, fruit in enumerate(fruits) if index != count])
    print({fruit: index for index, fruit in enumerate(fruits)})
    print(sum(index for index, _ in enumerate(fruits)))


def main() -> None:
    """Count what is walked"""
    count = len(sys.argv)
    fruits = ["apple", "banana", "cherry"]
    loops(fruits, count)
    comprehensions(fruits, count)


if __name__ == '__main__':
    main()
