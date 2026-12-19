"""sum(), any() and all() of a list or a set

Each is a function in the runtime headers, since c++'s nearest has another meaning.
`std::accumulate` adds in the type of the start it is given, so `0` would add floats as
ints, and its floats lose the error of every addition, where python's `sum()` carries
it in a compensation to the end. Every float here is exact in binary, so the sum
python printed before it compensated is the same.

`any()` and `all()` ask the truth of each element as python does: a str or a container
is true when it is not empty. All of nothing is true, as python has it.
"""


def mean(values: list[float]) -> float:
    """The mean of what was measured"""
    return sum(values) / len(values)


def describe(name: str, some: bool, every: bool) -> None:
    """Say which of the elements are true"""
    if every:
        print("all of the", name, "are true")
    elif some:
        print("some of the", name, "are true")
    else:
        print("none of the", name, "is true")


def main() -> None:
    """Add up, and ask whether any or all are true"""
    numbers = [3, 1, 2]
    prices = [1.5, 0.25, 2.0]
    flags = [True, False, True]
    empty: list[int] = []
    print(sum(numbers), sum(prices), sum(numbers, 10), sum(numbers, 0.5))
    print(sum(flags), sum(empty), sum({4, 5}), mean(prices))
    words = ["a", ""]
    groups: list[list[int]] = [[1], []]
    describe("flags", any(flags), all(flags))
    describe("words", any(words), all(words))
    describe("groups", any(groups), all(groups))
    describe("nothing", any(empty), all(empty))
    describe("whole numbers", any([0, 2]), all([1, 2]))

if __name__ == '__main__':
    main()
