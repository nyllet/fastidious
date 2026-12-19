"""The characters a loop over a str takes

Each one is a str in python and a char in c++, exactly as `word[0]` is, and it is
lowered the same way wherever a str is needed: built into a `std::string` to be kept,
counted or asked a str method, and compared with a character literal rather than with
the address of a string one.
"""


def vowels_in(word: str) -> list[str]:
    """The vowels of a word, in the order they come"""
    found: list[str] = []
    for character in word:
        if character in "aeiou":
            found.append(character)
    return found


def main() -> None:
    """Walk a str and use each character as the str python says it is"""
    word = "Hello, World"
    capitals = ""
    counts: dict[str, int] = {}
    bracketed = ""
    for character in word:
        if character.isupper():
            capitals += character
        if character == "o" or character.startswith("l"):
            counts[character] = len(character)
        kept: str = character
        bracketed += f"[{kept}]"
    print(bracketed)
    print(capitals, counts, vowels_in(word))


if __name__ == '__main__':
    main()
