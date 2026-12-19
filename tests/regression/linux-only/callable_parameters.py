"""Functions, nested functions and lambdas passed where a parameter is a Callable

A Callable parameter is a std::function_ref, which refers to what it is given while the
caller waits and is made to be passed by value; what it is called with is passed the way
a function's parameters are, a str by const reference. A lambda takes its parameters'
types from the annotation, a module level function is passed by its name, and one
Callable parameter can be handed on to another. A method takes one as a function does.
linux only, until libc++ has std::function_ref.
"""

from collections.abc import Callable


def each(words: list[str], action: Callable[[str], None]) -> None:
    """Act on each word"""
    for word in words:
        action(word)


def shout(word: str) -> None:
    """Print a word loudly"""
    print(word + "!")


def twice(action: Callable[[str], None], word: str) -> None:
    """Hand the action on, for the word twice"""
    each([word, word], action)


def combined(first: Callable[[int], int], second: Callable[[int], int], value: int) -> int:
    """Two functions, one after the other"""
    return second(first(value))


def repeated(times: int, produce: Callable[[], str]) -> str:
    """What the producer makes, so many times over"""
    made = ""
    for _ in range(times):
        made += produce()
    return made


class Counter:
    """Counts what passes a check"""

    def __init__(self) -> None:
        """Start at zero"""
        self.seen = 0

    def show(self, check: Callable[[int], bool], value: int) -> None:
        """Count the value if it passes"""
        if check(value):
            self.seen += 1


def main() -> None:
    """Pass a function, lambdas and a check on"""
    each(["a", "b"], shout)
    twice(shout, "c")
    step = 10
    print(combined(lambda value: value + 1, lambda value: value * step, 2))
    word = "ab"
    print(repeated(3, lambda: word + "-"))
    counter = Counter()
    counter.show(lambda value: value > 2, 5)
    counter.show(lambda value: value > 2, 1)
    print(counter.seen)


if __name__ == '__main__':
    main()
