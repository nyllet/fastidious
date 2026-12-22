"""Sets whose elements are tuples

A set becomes a `std::unordered_set`, and the standard library has no `std::hash` for a
`std::tuple`, nor may a program add one. python hashes a tuple from its elements, and
so does `fastidious::hash` in a runtime header, which a set of tuples is spelled with:
`std::unordered_set<std::tuple<int, int>, fastidious::hash>`. Every other set keeps
the plain `std::unordered_set<T>`.

set() of a list of tuples is built by `fastidious::to_set`, which picks the hash the
same way, rather than by a `std::unordered_set` whose type the iterators deduce and
which would ask for `std::hash`. A set holding a single tuple is printed, the only
order a set has that c++ and python agree on.
"""
import sys


def distinct_pairs(count: int) -> None:
    """Keep the distinct pairs of a list, and ask whether one is there"""
    pairs = [(count, 2), (3, 4), (count, 2)]
    distinct = set(pairs)
    print(len(distinct))
    seen = {(count, 2), (5, 6)}
    if (3, 4) in seen:
        print("seen")
    else:
        print("never seen")


def built_and_grown(count: int) -> None:
    """A comprehension of tuples, a declared empty set grown by add(), and tuples within tuples"""
    grid = {(row, column) for row in range(count + 1) for column in range(2)}
    print(len(grid))
    if (count, 1) in grid:
        print("corner")
    visited: set[tuple[int, int]] = set()
    visited.add((count, 2))
    visited.add((count, 2))
    print(len(visited))
    named = {("ann", count), ("bob", 2), ("ann", count)}
    print(len(named))
    print({((count, 2), "x")})


def main() -> None:
    """Keep tuples in sets"""
    count = len(sys.argv)
    distinct_pairs(count)
    built_and_grown(count)


if __name__ == '__main__':
    main()
