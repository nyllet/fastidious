"""A set whose elements are tuples

NOT SUPPORTED YET. fastidious accepts it and the c++ does not compile:

    static assertion failed: hash function must be copy constructible

A set becomes a `std::unordered_set`, and the standard library has no `std::hash` for a
`std::tuple`. python hashes a tuple from its elements, so what is missing is a hash
that does the same, in a runtime header, named by the set's type wherever its element
is a tuple.
"""


def main() -> None:
    """Keep the distinct pairs of a list"""
    pairs = [(1, 2), (3, 4), (1, 2)]
    distinct = set(pairs)
    print(len(distinct))
    seen = {(1, 2), (5, 6)}
    if (3, 4) in seen:
        print("seen")
    else:
        print("never seen")


if __name__ == '__main__':
    main()
