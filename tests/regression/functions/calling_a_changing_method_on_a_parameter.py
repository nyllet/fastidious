"""A function that calls a method changing the object it was handed

python hands a function the object itself, so what 'step' writes is seen by the
caller afterwards. A class instance is passed by const reference, and only a const
method may be called through one, so a parameter a changing method is called on is
passed by plain reference instead - the way a list parameter that is appended to is.

An attribute is reached the same way: a method calling a changing method on one of
the object's attributes changes the object, and is not const either.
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


class Owner:
    """Something that keeps a counter of its own"""

    def __init__(self) -> None:
        """Start a counter"""
        self.counter = Counter()

    def tick(self) -> int:
        """Count one on the counter it keeps"""
        return self.counter.step()

    def report(self) -> str:
        """Say how far its counter got"""
        return self.counter.report()


def bump(counter: Counter) -> int:
    """Count one on a counter that belongs to the caller"""
    return counter.step()


def main() -> None:
    """Count through a function and through an owner, and see it counted"""
    counter = Counter()
    print(bump(counter))
    print(bump(counter))
    print(counter.report())
    owner = Owner()
    owner.tick()
    print(owner.report())


if __name__ == '__main__':
    main()
