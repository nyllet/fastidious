"""`__del__` is python's destructor, and becomes the c++ one

python calls `__del__` when the last name for an object goes, which for a local is the
end of the function that built it. A c++ destructor runs at the end of the block, and
**the two orders agree**: CPython tears a frame's locals down in reverse, which is what
a scope does, so two objects built in order end in the opposite one.

    python      built | second | first
    generated   the same, byte for byte

**The class is moved rather than copied**, which the generated header says out loud: a
destructor that releases something must not run twice, and python never copies an
object implicitly either. The move is what lets a list hold one -
tests/regression/data_types/a_list_of_objects_that_end.py - and it leaves the object it
moved from inert, so `__del__` still runs exactly once per object.

The labels are read back after both objects are built, so the order the lines are
printed in is what this test compares - printing from the destructor is the only way to
see when it ran.
"""


class Noisy:
    """Say something as it ends"""

    def __init__(self, label: str) -> None:
        self.label = label

    def __del__(self) -> None:
        """Announce the end of this object"""
        print(self.label)

    def name(self) -> str:
        """Answer the label"""
        return self.label


def main() -> None:
    """Build two, read them, and let the block end"""
    first = Noisy('first')
    second = Noisy('second')
    print('built ' + first.name() + ' and ' + second.name())


if __name__ == '__main__':
    main()
