"""A class with no methods at all, only constants read through its name

Every rule that walks a class's methods has none to walk here, and the class is still
written as one with static constants in it.
"""


class Settings:
    """Values the program reads, and nothing it does"""

    LIMIT = 3
    GREETING = "hello"


def main() -> None:
    """Print the settings"""
    print(Settings.GREETING, Settings.LIMIT)


if __name__ == '__main__':
    main()
