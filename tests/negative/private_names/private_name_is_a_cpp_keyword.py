"""Rejected: a private member whose name, once stripped, is a c++ keyword

'__char' is private, so it is generated as 'char' - which c++ has already
taken. Every one of the 92 c++ keywords is reachable this way, so the stripped
name goes through the same check as a name written plainly.
"""
class Buffer:
    """Holds one byte"""

    def __init__(self, value: int):
        self.__char = value

    def size(self) -> int:
        """How many bytes this holds"""
        return 1

    def print_me(self) -> None:
        """avoid unused private member"""
        print(self.__char)
