"""A container literal holding whole numbers beside floats

python calls `[3, 1, 0.2]` a list of float and so does mypy; it prints the whole ones
as `3` and `1`, which is exactly what c++ writes for a `std::vector<double>` too. So
the faithful element type is the widest of them rather than the first of them: taking
the first would declare a `std::vector<int>` and make the 0.2 a *narrowing conversion*
the generated project refuses to compile.

**The order is the whole of it**, which is why both orders are here: `[0.2, 3, 1]` is
safe whatever the rule does, the float coming first and setting the type for the rest.
Only a list that meets a float later can narrow, so a test with the float at the front
would pass without proving anything.

A set asks the same question of the same helper, and `whole` shows the answer is still
`int` where nothing widens it.
"""


def main() -> None:
    """Build containers whose numbers are of both kinds"""
    late = [3, 1, 0.2]
    early = [0.2, 3, 1]
    seen = {2, 0.5}
    whole = [1, 2, 3]
    print(late)
    print(early)
    print(sorted(seen))
    print(whole)


if __name__ == '__main__':
    main()
