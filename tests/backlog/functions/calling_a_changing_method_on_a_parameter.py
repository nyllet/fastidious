"""A function that calls a method changing the object it was handed

python hands a function the object itself, so what 'step' writes is seen by the
caller afterwards. A class instance is passed by const reference here, and only a
const method may be called through one - so the generated c++ does not compile:
passing 'const Counter' as 'this' argument discards qualifiers.

What it is waiting for is the parameter being passed by plain reference once a
method called on it writes the object, the way a list parameter that is appended to
already is.
"""


class Counter:
    """Something that counts"""

    def __init__(self) -> None:
        """Start at zero"""
        self.total = 0

    def step(self) -> int:
        """Count one, and say how many so far"""
        self.total = self.total + 1
        return self.total

    def report(self) -> str:
        """Say how far it got"""
        return f"counted {self.total}"


def bump(counter: Counter) -> int:
    """Count one on a counter that belongs to the caller"""
    return counter.step()


def main() -> None:
    """Count through a function, and see it counted"""
    counter = Counter()
    print(bump(counter))
    print(counter.report())


if __name__ == '__main__':
    main()
