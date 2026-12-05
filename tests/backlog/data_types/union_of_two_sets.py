"""The union of two sets

`left.union(right)` answers a new set holding what either holds. c++ has
`std::set_union`, which wants sorted ranges and so does not fit the
`std::unordered_set` a python set is spelled as - the honest shape is a copy of one
with the other inserted into it, which is what a helper would do.

What it waits for: `fastidious::union_of(left, right)` beside `sorted` and `strip`,
answering a set of the same element type, and the call typed as that set so what it
answers can be walked and counted.

python spells the same thing `left | right`, and `|` has no lexer rule here - so the
operator is a second piece of work and not this one.
"""


def main() -> None:
    """Join two sets and count what came out"""
    left = {1, 2}
    right = {2, 3}
    both = left.union(right)
    print(len(both))


if __name__ == '__main__':
    main()
