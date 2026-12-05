"""Walking a dict with .items()

`for key, value in scores.items():` becomes a **structured binding** over the dict's
entries:

    for (const auto& [key, value] : scores.entries()) {

which is what a c++ programmer would write, and is why `fastidious::dict` exposes
`entries()` as a pair view alongside iterating keys directly.

Two names in a for target are otherwise refused: c++ has to know how wide the thing
being bound is and what each part means, and a dict entry is the only pair fastidious
understands so far. See tests/negative/datatypes/unpacking_an_int_into_two_names.py.

The order is the dict's insertion order, in both languages - which is the whole reason
`fastidious::dict` is a Boost.MultiIndex container rather than a `std::unordered_map`.
So `zebra` comes out first here even though it sorts last.
"""


def total_of(scores: dict[str, int]) -> int:
    """Add up the values, taking the dict as a parameter"""
    total: int = 0
    counted: int = 0
    for name, score in scores.items():
        total = total + score + len(name)
        counted = counted + 1
    if counted != len(scores):
        print("walked the wrong number of entries")
    return total


def main() -> None:
    """Walk a dict by key and value"""
    scores: dict[str, int] = {"zebra": 5, "apple": 3, "mango": 9}

    for name, score in scores.items():
        print(name)
        print(score)

    print(total_of(scores))

    empty: dict[str, int] = {}
    for name, score in empty.items():
        print(name)
        print(score)
    print("done")


if __name__ == '__main__':
    main()
