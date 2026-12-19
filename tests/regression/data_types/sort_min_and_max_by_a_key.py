"""list.sort(), min() and max(), each with a key or without

list.sort() is std::ranges::sort, and stable_sort once there is a key, since the order of
equal elements shows through one. min() and max() of a container raise ValueError when
it is empty, where std::ranges::min has undefined behaviour, so those go through the
runtime header; of values side by side they are std::min and std::max of an initializer
list, which answers a copy rather than a reference to a temporary. Either way the first
of equals is the answer, as in python.
"""


class Dog:
    """A dog of a name and an age"""

    def __init__(self, name: str, age: int) -> None:
        """Make it"""
        self.name = name
        self.age = age


def print_by_age(dogs: list[Dog]) -> None:
    """Sort the caller's list, oldest first, and print the youngest and oldest"""
    dogs.sort(key=lambda dog: dog.age, reverse=True)
    for dog in dogs:
        print(dog.name)
    print(min(dogs, key=lambda dog: dog.age).name, max(dogs, key=lambda dog: dog.age).name)


def main() -> None:
    """Sort words in place, and pick from words, letters, numbers, a dict and dogs"""
    words = ["pear", "fig", "banana", "kiwi", "plum"]
    words.sort()
    print(words)
    words.sort(reverse=True)
    print(words)
    words.sort(key=len)
    print(words)
    words.sort(key=lambda word: word[-1], reverse=True)
    print(words)
    print(min(words), max(words), min(words, key=len), max(words, key=len))
    print(min("hello"), max("hello", key=lambda letter: letter != "l"))
    print(min(3, 1, 2), max(4, 9), max(2.5, 1.5, key=lambda number: -number))
    first = "zebra"
    print(min(first, "apple"), max([1, 5, 3]), min({7, 3, 9}))
    counts = {"a": 3, "b": 1, "c": 2}
    print(max(counts, key=lambda letter: counts[letter]))
    dogs = [Dog("rex", 3), Dog("fido", 7), Dog("bo", 7)]
    print_by_age(dogs)
    print(dogs[0].name)
    empty: list[int] = []
    try:
        print(max(empty))
    except ValueError as error:
        print(error)


if __name__ == '__main__':
    main()
