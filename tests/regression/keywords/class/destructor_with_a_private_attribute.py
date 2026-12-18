"""A class with a __del__ and a private attribute, kept in a list

A class with a destructor is moved rather than copied, and its move constructor takes
every attribute across, the private ones included.
"""


class Door:
    """A door that closes when it goes"""

    def __init__(self, name: str) -> None:
        """Open it"""
        self.name = name
        self.__hinges = 2

    def __del__(self) -> None:
        """Close it"""
        print("closing", self.name, "on", self.__hinges, "hinges")


def main() -> None:
    """Keep one door in a list"""
    doors = [Door("front")]
    print(len(doors))


if __name__ == '__main__':
    main()
