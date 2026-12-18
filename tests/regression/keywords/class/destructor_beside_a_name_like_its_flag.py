"""A class with __del__ whose own names are the ones its hidden flag would take

A class that ends is given a flag its moved-from objects are marked with, which needs
a name nothing in the class is written under. Door has an attribute and a parameter
of that name, the parameter written with an underscore so as not to shadow the
attribute; Gate has the parameter alone, which would shadow the flag just the same.
"""


class Door:
    """A door that says where it led as it closes"""

    def __init__(self, moved_from: str) -> None:
        """Remember where it leads from"""
        self.moved_from = moved_from

    def __del__(self) -> None:
        """Close it"""
        print("closing the door from", self.moved_from)


class Gate:
    """A gate that says where it led as it closes"""

    def __init__(self, moved_from: str) -> None:
        """Remember where it leads from"""
        self.origin = moved_from

    def __del__(self) -> None:
        """Close it"""
        print("closing the gate from", self.origin)


def main() -> None:
    """Open a door and a gate, and let each close at the end of its block"""
    door = Door("hall")
    print(door.moved_from)
    gate = Gate("field")
    print(gate.origin)


if __name__ == '__main__':
    main()
