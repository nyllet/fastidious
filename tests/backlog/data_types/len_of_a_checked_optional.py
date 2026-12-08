"""The length of a str | None that has been checked

fastidious accepts this, and the c++ it writes does not compile:

    std::ssize(text)        no std::ssize for a std::optional

The `is None` guard proves `text` holds a value from there on, and a call that takes a
plain str - a method, or a function of the author's own - already reaches it as
`text.value()`. `len()` is lowered by a path of its own that does not, so what it waits
for is that path asking the same question.
"""


def length(text: str | None) -> int:
    """Count the characters, or answer 0 for nothing"""
    if text is None:
        return 0
    return len(text)


def main() -> None:
    """Measure nothing and something"""
    print(length(None))
    print(length("abc"))


if __name__ == '__main__':
    main()
