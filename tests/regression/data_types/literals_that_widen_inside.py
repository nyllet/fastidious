"""Container literals whose inner parts hold an int in one place and a float in another

python widens an int beside a float to float, and it does so all the way down:
`[[1], [0.5]]` is a list of lists of float. Each inner literal is a c++ container
spelling its own type, and a `std::vector<int>` does not convert to a
`std::vector<double>`, so the widened type of the whole is what every inner literal is
written as. A dict widens its keys and its values the same way.

c++ prints a whole double without its point, as python prints the int it was given,
so the output agrees too.
"""


def main() -> None:
    """Print literals whose inner parts widen"""
    grid = [[1], [0.5]]
    other = [[0.5], [1]]
    pairs = [(1, 2), (0.5, 2)]
    scores = {"a": [1], "b": [0.5]}
    flat = {"a": 1, "b": 0.5}
    keyed = {1: "x", 0.5: "y"}
    nested = {"a": {"x": 1}, "b": {"y": 0.5}}
    print(grid, other, pairs)
    print(scores, flat, keyed, nested)


if __name__ == '__main__':
    main()
