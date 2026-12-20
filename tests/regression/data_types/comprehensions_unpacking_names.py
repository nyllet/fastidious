"""Comprehensions walking a dict, and unpacking each element into names

A c++ lambda cannot unpack its parameter, so one taking several names takes the element
whole and binds them first: `[](const auto& entry) { const auto& [name, age] = entry;
return ...; }`. A dict's items() are the entries fastidious::dict keeps, and a list of
tuples is unpacked the same way, as a for loop unpacks either.

A dict walked as it is hands over its keys, in the order they were inserted, as it does
in a for loop. A name bound from an entry still lives in the dict, so a later for's
lambda refers to it where an int is copied.
"""
import sys


def from_a_dict(ages: dict[str, int]) -> None:
    """Invert, filter and walk a dict"""
    print({age: name for name, age in ages.items()})
    print([name for name, age in ages.items() if age > 30])
    print([name for name in ages if ages[name] < 35])
    print(min(name for name in ages))
    print([age for _, age in ages.items()])
    print([f"{name}{i}" for name, age in ages.items() for i in range(age % 3)])
    print(sum(age for _, age in ages.items()))


def from_tuples(given: int) -> None:
    """Unpack a list of tuples"""
    pairs = [(1, "one"), (2, "two"), (given + 2, "three")]
    print([word * number for number, word in pairs])
    print(sum(number for number, _ in pairs))
    print(max(len(word) + number for number, word in pairs))
    print("/".join(word for number, word in pairs if number % 2 == 1))
    print({word: number for number, word in pairs})


def main() -> None:
    """Comprehensions of several names"""
    given = len(sys.argv)
    from_a_dict({"ann": 31 + given, "bo": 25, "cy": 40})
    from_tuples(given)


if __name__ == "__main__":
    main()
