"""A loop variable deliberately left unread

The underscore is how both languages say a name is there to be ignored, and it is the
way out the unread-loop-variable rule names. Four shapes take it: a list walked for its
length alone, a counted loop, a dict walked for its keys, and a dict walked for neither
- where both names of the pair are ignored.

**The generated loop has to say the same thing**, or a name the author already marked as
unread would fail the build: the declaration carries `[[maybe_unused]]`. The last shape
is the one that makes this more than tidiness. `for (const auto& [_, _entry] : ...)` is
*unused structured binding declaration* without it, because a structured binding is
unused unless something reads one of its names - and **pylint is content with that
shape**, so nothing else checks it.

A bare `_` needs no attribute, being a placeholder in c++26 that is exempt by the
language. It is marked anyway, so that one spelling of "ignore this" does not quietly
rest on a different mechanism from the other.

The counts come from the command line so that no condition here is one cppcheck can
fold into always true, and each loop body does more than add to a running total, so
that none of them is reported as a raw loop a std::distance would replace. Both are
what the gate checks over the generated project.
"""

import sys


def main() -> None:
    """Walk four things without reading what each turn bound"""
    values = [1, 2, 3, len(sys.argv)]
    scores: dict[str, int] = {"zebra": 8, "apple": 3}
    walked = 0
    for _ in values:
        walked = walked + 1
        print(walked)
    counted = 0
    for _ in range(3):
        counted = counted + 2
        print(counted)
    keys = 0
    for name, _ in scores.items():
        print(name)
        keys = keys + 1
    print(keys)
    pairs = 0
    for _, _entry in scores.items():
        pairs = pairs + 1
        print(pairs)


if __name__ == '__main__':
    main()
