"""sorted() with a key, reversed, or both

python's key is what c++ calls a projection, so a lambda, a function, len and str can each
be one as they are - len as std::ranges::size, and str as an object of the runtime header,
since to_string is a set of overloads, which c++ cannot pass. reverse=True is
std::ranges::greater. The sort is stable either way round, as python's is: the ties below
keep the order they came in. A lambda captures what it uses of the function around it by reference, as a
nested function does, and its parameter takes the element type of what is sorted.
"""


class Dog:
    """A dog of a name and an age"""

    def __init__(self, name: str, age: int) -> None:
        """Make it"""
        self.name = name
        self.age = age


def last_letter(word: str) -> str:
    """The last letter of a word"""
    return word[-1]


def print_oldest_first(dogs: list[Dog]) -> None:
    """The dogs' names, oldest first, those of an age in the order they came"""
    for dog in sorted(dogs, key=lambda dog: dog.age, reverse=True):
        print(dog.name)


def nearest_first(numbers: list[int], target: int) -> list[int]:
    """The numbers, nearest the target first, from a nested function"""

    def ordered() -> list[int]:
        return sorted(numbers, key=lambda number: (number - target) * (number - target))

    return ordered()


def main() -> None:
    """Sort words, letters, numbers, objects and the keys of a dict"""
    words = ["pear", "fig", "banana", "kiwi", "plum"]
    print(sorted(words, key=len))
    print(sorted(words, key=len, reverse=True))
    print(sorted(words, reverse=True))
    print(sorted(words, key=last_letter))
    print(sorted([10, 9, 100, 1], key=str))
    print(sorted(words, key=lambda word: word[1]))
    print(sorted("hello", key=lambda letter: letter != "l"))
    print_oldest_first([Dog("rex", 3), Dog("fido", 7), Dog("bo", 3)])
    print(nearest_first([1, 9, 4, 6], 5))
    counts = {"a": 3, "b": 1, "c": 2}
    print(sorted(counts, key=lambda letter: counts[letter]))


if __name__ == '__main__':
    main()
