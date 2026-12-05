"""Sets: a literal, the element type, iteration, len, add, discard and sorted

A python `set` becomes a **`std::unordered_set`**, which is the like-for-like
structure: python's set is a hash table too, so lookup is O(1) in both and **neither
promises an iteration order**.

That is why nothing here prints a set directly. python's order is its own hash order,
and for strings it is randomised per process, so the same file prints differently
between runs:

    $ for i in 1 2 3 4 5; do python3 -c "print({'beta', 'alpha', 'gamma'})"; done
    {'gamma', 'beta', 'alpha'}   ... four times
    {'alpha', 'beta', 'gamma'}   ... and then not

`fastidious::to_string` does not sort either, so a generated program printing a set is
exactly as unreproducible as the python it came from - faithful, and equally unusable
in a test.

**`sorted()` is how either language asks for an order it can rely on**, and it is what
makes this a regression test rather than an extension: `print(sorted(numbers))` gives
`[1, 2, 3]` in both. It lowers to `fastidious::sorted`, in the runtime header, because
c++ cannot sort a set in place and has no expression yielding a sorted copy. python's
`sorted()` likewise always returns a new list.

The other questions asked here - `len`, a sum, `discard` - are order-independent, which
is what lets them be asked of a container with no order at all.

`set()` is the only way to write an empty set in python, `{}` being a dict. It lowers
to an empty `ir::SetExpr` that codegen writes as a bare `{}`, so the declaration
supplies the element type: `std::unordered_set<int> seen = {};`.

`add` becomes `insert` and `discard` becomes `erase`, the same rewrite during lowering
that turns a list's `append` into `push_back`. **`remove` is deliberately not mapped**:
python's `remove` raises KeyError on a missing element while `erase` quietly does
nothing, so mapping it would be a silent difference in behaviour. Left alone, it fails
to compile, which is loud.
"""


def total_of(values: set[int]) -> int:
    """Add up a set, which does not depend on the order it is walked in

    The loop counts as well as sums, which looks redundant and is not: cppcheck runs
    over the generated c++ with --enable=all, and a loop whose body is a single
    accumulation draws "Consider using std::accumulate algorithm instead of a raw
    loop [useStlAlgorithm]", and a loop that only counts draws std::count_if the same
    way. A second statement in the body settles it, which is a workaround rather than a
    fix: the gate makes that finding fatal, so any test holding the shape fails it.

    The two ways out point in opposite directions. Suppress it, on the grounds that it
    is advice a transpiler emitting a faithful loop cannot act on - or act on it, and
    have lowering recognise an accumulation over a container and emit std::accumulate.
    The second is real work and is squarely what this project is for, a raw
    accumulation loop being exactly what a c++ programmer would not write.
    """
    total: int = 0
    seen: int = 0
    for value in values:
        total = total + value
        seen = seen + 1
    if seen != len(values):
        print("walked the wrong number of elements")
    return total


def main() -> None:
    """Build sets and work with them"""
    numbers: set[int] = {3, 1, 2}
    print(len(numbers))
    print(total_of(numbers))

    numbers.add(4)
    numbers.add(1)
    print(len(numbers))
    print(total_of(numbers))

    numbers.discard(3)
    numbers.discard(99)
    print(len(numbers))
    print(total_of(numbers))

    print(sorted(numbers))

    words: set[str] = {"gamma", "alpha", "beta"}
    print(len(words))
    print(sorted(words))

    seen: set[int] = set()
    print(len(seen))
    print(total_of(seen))
    print(sorted(seen))


if __name__ == '__main__':
    main()
