"""Take one set away from another

NOT SUPPORTED YET. fastidious refuses it with

    fastidious has no c++ meaning for 'set' - 'set' yet

python answers a new set holding what the left one has and the right one does not, and
mypy is content. It is the one thing python still subtracts that is not a number, which
is why the operand rule names it rather than lumping it in with `'a' - 'b'`.

`std::ranges::set_difference` is **not** the answer as it stands: it wants both ranges
SORTED, and a `std::unordered_set` is deliberately unordered here - python's set is a
hash table and fastidious matches it. So this waits on a small helper in the runtime
header that walks the left set and keeps what the right one does not contain, which is
O(n) rather than the sort the standard algorithm would cost.

The other three set operators - `|`, `&` and `^` - are not in the lexer at all, so they
are a grammar gap rather than this one. They want the same helper beside this.
"""


def main() -> None:
    """Take one set away from another"""
    left: set[int] = {1, 2, 3}
    right: set[int] = {2}
    print(sorted(left - right))


if __name__ == '__main__':
    main()
