"""A decorator with a space between the '@' and its name

python reads '@' and the name as two tokens, so the space between them is allowed,
and the name is still the decorator's rather than a reference to the builtin.
"""


class Counter:
    """Counts nothing, but knows where counting starts"""

    @ staticmethod
    def start() -> int:
        """Where counting starts"""
        return 1


def main() -> None:
    """Print where counting starts"""
    print(Counter.start())


if __name__ == '__main__':
    main()
