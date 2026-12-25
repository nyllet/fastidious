"""Names invented for a with that names nothing

The variable is named after its class, and must neither hide a name in scope
around it nor be hidden by one inside it, which -Wshadow refuses. So the outer
block gives way to a local it holds, the inner one to the outer, and a class
whose name is a c++ keyword once it is lower case gives way to the keyword.
Two blocks side by side hide nothing of each other, and both keep the name.
"""
import sys


class Register:
    """Record entering and leaving"""

    def __init__(self, name: str) -> None:
        """Remember the name"""
        self.name = name

    def __enter__(self) -> Register:
        """Say the block has started"""
        print('enter ' + self.name)
        return self

    def __exit__(self, _kind: object, _value: object, _trace: object) -> None:
        """Say the block has ended"""
        print('exit ' + self.name)


class TimedBlock:
    """Mark the start and stop of something timed"""

    def __init__(self, name: str) -> None:
        """Remember the name"""
        self.name = name

    def __enter__(self) -> TimedBlock:
        """Say the clock has started"""
        print('start ' + self.name)
        return self

    def __exit__(self, _kind: object, _value: object, _trace: object) -> None:
        """Say the clock has stopped"""
        print('stop ' + self.name)


def main() -> None:
    """Nest blocks, and put two side by side"""
    with TimedBlock('outer'):
        timed_block = len(sys.argv)
        with TimedBlock('inner'):
            print(timed_block)
        print(timed_block + 1)
    with TimedBlock('again'):
        print('again')
    with Register('the register'):
        print('registered')


if __name__ == '__main__':
    main()
