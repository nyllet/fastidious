"""A module declaring a class of its own name, and a constant and a function beside it"""

START = 1


class Counter:
    """Counts up from where it is told"""

    def __init__(self, start: int) -> None:
        """Start counting"""
        self.value = start

    def step(self) -> int:
        """Count one more, and answer the count"""
        self.value += 1
        return self.value


def fresh() -> Counter:
    """A counter at the start"""
    return Counter(START)
