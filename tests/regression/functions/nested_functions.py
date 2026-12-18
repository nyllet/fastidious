"""Functions declared inside other functions

c++ has no function inside a function, so a nested def becomes what python's def
binds: a local, holding a lambda. It is declared in the block the def stands in, as
any other local is, and a return in it leaves the lambda - even inside main, whose
own return would end the program.

The lambda captures nothing yet, so a nested function uses its parameters, module
constants and other module functions, and not the locals of the function around it.
A docstring is asked of it only where pylint asks for one, which is nowhere.
"""

SEPARATOR = ", "


def joined(first: str, second: str) -> str:
    """The two words, separated"""
    return first + SEPARATOR + second


def describe(count: int, first: str, second: str) -> str:
    """Describe how many words there are, and which"""

    def plural(amount: int) -> str:
        if amount == 1:
            return ""
        return "s"

    def listed(one: str, other: str) -> str:
        return joined(one, other) + "."

    return f"{count} word{plural(count)}: {listed(first, second)}"


class Shelf:
    """A shelf of books"""

    def __init__(self, books: list[str]) -> None:
        """Put the books on it"""
        self.books = books

    def longest(self) -> str:
        """The longest title on the shelf"""

        def longer(first: str, second: str) -> str:
            if len(second) > len(first):
                return second
            return first

        found = ""
        for book in self.books:
            found = longer(found, book)
        return found


def main() -> None:
    """Use a nested function from main, and from a block inside it"""

    def say(text: str) -> None:
        if not text:
            return
        print(text)

    say(describe(1, "one", "one"))
    say(describe(2, "one", "two"))
    say("")
    if Shelf(["dune", "emma"]).longest():
        def shout(text: str) -> str:
            def louder(again: str) -> str:
                return again + "!"

            return louder(text + "?")

        say(shout(Shelf(["it", "ulysses", "emma"]).longest()))
    say("done")


if __name__ == '__main__':
    main()
