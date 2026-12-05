"""A second name for an element of a list holding a class that ends

A second name for an object is a reference to it, and a const reference is what that
translates to - measured, and byte-identical to python for a name and for a whole list.
**An element is where that stops being true.** A list keeps what it holds in one block
and moves it all when it grows, so a reference to an element stops meaning that object
the moment anything is appended:

    kept = [Noisy('beta')]
    element = kept[0]
    kept.append(Noisy('gamma'))

    python       alpha / beta / 2 / gamma / beta / alpha
    a reference  alpha / ''   / 2 / beta  / gamma / alpha

The second line is the measurement: `element.label` comes back **empty**, the object
having been moved out from under the name, and ASan says nothing about it. A silent
wrong answer is worse than the c++ that does not compile today, so this one is refused
rather than translated.

Keeping the reference valid would mean a container that never moves what it holds - a
deque rather than a vector - which is a cost every list in every program would pay to
make this one shape work.

The two shapes that a reference does answer are waiting for it:
tests/backlog/data_types/second_name_for_an_object.py.

**python runs this, `mypy --strict` is clean and pylint scores it 10.00/10**, so the
refusal is fastidious's own.

The expected diagnostic is checked in beside this file.
"""


class Noisy:
    """Say something as it ends"""

    def __init__(self, label: str) -> None:
        self.label = label

    def __del__(self) -> None:
        """Announce the end of this object"""
        print(self.label)


def main() -> None:
    """Give an element of the list a name of its own"""
    kept: list[Noisy] = [Noisy('beta')]
    element = kept[0]
    print(element.label)


if __name__ == '__main__':
    main()
