"""The list methods that change a list or ask it a question

Each does what python's does. Two are c++'s own: `extend` is `append_range` and
`reverse` is `std::ranges::reverse`. `copy` is c++23's `auto(numbers)`, which says "a
copy" of whatever it is given. The rest are functions in
usr/include/fastidious/element.hpp, because python's meaning is not the member of the
same name: `insert` clamps a position past either end where the member's would be
undefined behaviour, `index` and `remove` raise ValueError where nothing is found, and
`count` compares a str literal with a std::string, which std::ranges::count will not do.

A list extended with itself is copied first, the range given to append_range being
forbidden to overlap the vector; python reads the list as it was.
"""


def main() -> None:
    """Build a list up, ask it questions, and take it apart"""
    numbers = [3, 1, 2]
    numbers.extend([7, 8])
    numbers.insert(0, 9)
    numbers.insert(-1, 5)
    numbers.insert(99, 6)
    numbers.insert(-99, 4)
    print(numbers)
    print(numbers.index(7), numbers.count(1), numbers.count(0))
    numbers.remove(1)
    numbers.reverse()
    copied = numbers.copy()
    copied.append(0)
    print(numbers, copied)
    numbers.extend(numbers)
    print(numbers)
    names = ["ann", "bob", "ann"]
    print(names.count("ann"), names.index("bob"))
    try:
        names.remove("eve")
    except ValueError as error:
        print(error)
    try:
        print(names.index("eve"))
    except ValueError as error:
        print(error)


if __name__ == '__main__':
    main()
