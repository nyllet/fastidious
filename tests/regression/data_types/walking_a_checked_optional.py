"""Counting and walking an optional that has been checked

Past an `is None` guard an optional is known to hold a value, and `len()`, `sorted()`,
`set()` and a `for` loop all mean the container it holds:

    len(text)               std::ssize(text.value())
    for item in items:      for (const auto& item : items.value())

**Leaving out the `.value()` is silent for a loop.** A `std::optional` is a range of
its own, of no element or one, so the loop compiles and walks the optional:
it runs once, with the whole list as its variable, and prints `[3, 1, 3]` where python
prints each number. `len()` would not compile, and `sorted()` and `set()` were refused.
"""


def walk(items: list[int] | None, text: str | None, words: set[str] | None) -> None:
    """Count and walk three optionals once all three are known to hold something"""
    if items is None or text is None or words is None:
        print("nothing to walk")
        return
    print(len(items))
    print(len(text))
    print(sorted(items))
    print(sorted(set(items)))
    print(len(set(text)))
    print(sorted(words))
    for item in items:
        print(item)
    for letter in text:
        print(letter)


def main() -> None:
    """Walk real containers, then nothing"""
    numbers = [3, 1, 3]
    walk(numbers, "abba", {"b", "a"})
    walk(None, None, None)


if __name__ == '__main__':
    main()
