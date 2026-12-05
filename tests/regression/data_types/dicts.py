"""Dictionaries: a literal, lookup, assignment, len and iteration

A python dict becomes a **`fastidious::dict<K, V>`**, defined in the runtime header
`usr/include/fastidious/dict.hpp`. No standard c++ container has python's semantics:
a dict is walked in **insertion order** (guaranteed since 3.7) *and* looks a key up in
O(1). `std::map` is sorted, `std::unordered_map` is unordered, and
`absl::flat_hash_map` is unordered too - deliberately so, its own documentation warning
that converting to it "can expose latent bugs where the code incorrectly depends on
iteration order".

`fastidious::dict` is built on **Boost.MultiIndex**, which keeps two views of one set
of entries: a sequenced index in insertion order and a hashed index on the key. Boost
is header only, so nothing is linked; the generated CMakeLists gets a
`find_package(Boost REQUIRED)` **only when a dict is actually used**, so a program
without one neither pays the compile time nor asks its user to install boost.

That the ordering really is python's is the point of this file: `zebra` is inserted
first and stays first, an existing key keeps its position when its value is changed,
and a new key goes on the end.

Two rules fastidious enforces about dicts, both with negative tests:
`mixed_value_types_in_a_dict.py` - every value must have the same type, since
`fastidious::dict` holds one - and `use_dict_items.py` - do not look a value up again
inside `for key in d`.

`.items()`, `.keys()`, `.values()` and `del` are not implemented yet.
"""


def describe(scores: dict[str, int]) -> None:
    """Take a dict as a parameter"""
    print(scores)
    print(len(scores))


def main() -> None:
    """Build a dict and work with it"""
    scores: dict[str, int] = {"zebra": 5, "apple": 3, "mango": 9}
    print(scores)
    print(scores["apple"])
    print(len(scores))

    scores["beta"] = 4
    scores["zebra"] = 99
    print(scores)

    for name in scores:
        print(name)

    describe(scores)

    empty: dict[str, int] = {}
    print(empty)
    print(len(empty))


if __name__ == '__main__':
    main()
