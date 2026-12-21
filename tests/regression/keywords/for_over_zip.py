"""For loops and comprehensions walking lists side by side with zip()

zip() becomes std::views::zip, and the names it is walked into a structured binding,
as `for (const auto& [fruit, quantity] : std::views::zip(fruits, quantities))`. Both
stop at the end of the shortest list, which is what python's zip() does without
strict=.
"""
import sys


def loops(fruits: list[str], quantities: list[int], prices: list[float]) -> None:
    """Walk two lists and three, and lists of different lengths"""
    for fruit, quantity in zip(fruits, quantities):
        print(f"{fruit}: {quantity}")
    for fruit, quantity, price in zip(fruits, quantities, prices):
        print(fruit, quantity * price)
    total = 0
    for first, second in zip(quantities, [2, 4, 6, 8]):
        total += first * second
    print(total)


def comprehensions(fruits: list[str], quantities: list[int], prices: list[float]) -> None:
    """Walk lists side by side in a comprehension and a generator expression"""
    print([fruit + str(quantity) for fruit, quantity in zip(fruits, quantities) if quantity > 2])
    print(sum(quantity * price for quantity, price in zip(quantities, prices)))
    print({fruit: quantity * 2 for fruit, quantity in zip(fruits, quantities)})


def main() -> None:
    """Walk lists side by side"""
    fruits = ["apple", "banana", "cherry"]
    quantities = [5, 3, len(sys.argv)]
    prices = [1.5, 2.25]
    loops(fruits, quantities, prices)
    comprehensions(fruits, quantities, prices)


if __name__ == '__main__':
    main()
