"""A generator expression handed to sum(), any(), all(), min(), max() or str.join()

Each becomes the c++ algorithm that does what the builtin does, given the element and
the `if` as lambdas: `std::ranges::any_of` and `all_of`, `count_if` for a sum of ones
with a condition, and `fold_left` for any other whole-number sum, the condition and the
element being a filter and a transform of what is walked.

min() and max() go through the runtime header's, since `std::ranges::min` of an empty
range is undefined where python raises ValueError, and so does a sum of floats: python
adds those with a compensation, which is why ten tenths are one here and not
0.9999999999999999.

The element is written before the name it walks with, so the lambda's own scope answers
for it.
"""
import sys


class Basket:
    """Weights, and a limit to measure them against"""

    def __init__(self, weights: list[int]) -> None:
        """Weigh what is put in"""
        self.weights = weights
        self.limit = len(weights)

    def heavy(self) -> int:
        """How many weigh more than the limit"""
        return sum(1 for weight in self.weights if weight > self.limit)

    def light(self) -> int:
        """What the rest weigh together"""
        return sum(weight for weight in self.weights if weight <= self.limit)


def describe(values: list[int], limit: int) -> None:
    """Say what any() and all() find among the values"""
    if any(value > limit for value in values):
        print("some are above", limit)
    if all(value > 0 for value in values if value != limit):
        print("all but", limit, "are positive")
    words: list[str] = ["", "alpha", ""]
    if not all(word for word in words):
        print("some words are empty")


def main() -> None:
    """Fold the values every way"""
    given = len(sys.argv)
    values: list[int] = [given, 4, 9, 16]
    limit = given + 5
    print(sum(value * value for value in values))
    print(sum(value for value in values if value < limit))
    print(sum(1 for value in values if value > limit))
    print(sum(value / 2 for value in values))
    tenths: list[int] = [given] * 10
    print(sum(tenth / (10 * given) for tenth in tenths))
    describe(values, limit)
    print(min(value - limit for value in values))
    words: list[str] = ["alpha", "beta", "gamma"]
    print(max(len(word) for word in words if word != "beta"))
    print(", ".join(word.upper() for word in words))
    print("-".join(word for word in words if len(word) > given + 3))
    basket = Basket(values)
    print(basket.heavy(), basket.light())
    try:
        print(max(value for value in values if value > limit * limit))
    except ValueError as error:
        print("ValueError:", error)


if __name__ == '__main__':
    main()
