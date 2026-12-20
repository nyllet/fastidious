"""Two names unpacking a tuple of two each turn of a for loop

`for name, score in scores:` over tuples of two becomes the same **structured binding**
a dict's `.items()` does:

    for (const auto& [name, score] : scores) {

c++ binds the names while compiling, so it has to know how many parts each element
has, and a tuple's type says so. A tuple of another size, a str or a number is refused
in mypy's words, in tests/negative/datatypes/; a list is refused too, its length being
something only a run knows.

The pairs come from a literal, from a function and from an argument, and a name with a
leading underscore says that half is ignored.
"""

def extremes(values: list[int]) -> list[tuple[str, int]]:
    """The smallest and the largest value, each with its name"""
    return [("lowest", min(values)), ("highest", max(values))]


def total(scores: list[tuple[str, float]]) -> float:
    """Add up the second half of every pair"""
    added = 0.0
    for _, score in scores:
        added += score
    return added


def main() -> None:
    """Walk three lists of pairs"""
    scores = [("ada", 2.5), ("bob", 1.0), ("cy", 4.0)]
    for name, score in scores:
        print(f"{name} scored {score}")
    print(total(scores))
    for name, value in extremes([4, 1, 7]):
        print(name, value)


if __name__ == '__main__':
    main()
