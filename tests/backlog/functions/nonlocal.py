"""A nested function that changes a name of the function around it, through nonlocal

Without 'nonlocal', python makes an assigned name a local of the nested function, which
is why fastidious refuses assigning one today:
tests/negative/functions/nested_function_assigning_a_name_around_it.py. With it, the
name is the outer one, and the lambda's capture by reference already means exactly that.

Waiting for the keyword, which the lexer refuses.
"""


def counted(words: list[str]) -> int:
    """How many of the words are long"""
    total = 0

    def count(word: str) -> None:
        nonlocal total
        if len(word) > 3:
            total += 1

    for word in words:
        count(word)
    return total


def main() -> None:
    """Count the long words"""
    print(counted(["a", "fastidious", "program", "is"]))


if __name__ == '__main__':
    main()
