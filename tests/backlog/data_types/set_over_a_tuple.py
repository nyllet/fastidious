"""set() over a tuple, which python walks and fastidious refuses for now.

A tuple's width and the type of each position are part of its type, so
std::get<N> is the only way to reach an element and there is no walk to hand
a set constructor. Building a vector of the elements first would work, and
only while every position holds the same type - which is a decision about
what a mixed tuple should then do, rather than a line of missing code.
"""


def main() -> None:
    """Collect the elements of a tuple."""
    pair = (3, 1, 3)
    print(sorted(set(pair)))


if __name__ == "__main__":
    main()
