"""random.choice picks one element of a container

python seeds its random module once per process and hands every caller the same
generator; c++ has no such thing, so the generator lives in
`usr/include/fastidious/random.hpp` - one per thread, seeded once - and
`random.choice(x)` lowers to a call on it.

**`random` is a module rather than a value**, so there is no member access for codegen
to write. Left alone it reaches the generated c++ as `random.choice`, where `random` is
C's `random()` from `<cstdlib>` and the author is told about a libc function they never
wrote. Lowering rewrites it the way it rewrites `sorted()`, and the invented name
carries its own header.

**The element comes back by value.** `decltype(*begin())` would hand back whatever the
container's iterator yields, and for a `std::vector<bool>` that is a proxy holding a
pointer into the container on libc++ - so `picked = random.choice([True, False])` would
read a dead temporary on FreeBSD and macOS while working on linux, where the same type
is a plain bool.

Nothing here prints a random value, which it cannot: the two loops end when the choice
goes their way, and every list that is printed from holds one value repeated, so both
languages print the same text however the draw falls.
"""

import random


def main() -> None:
    """Wait for each answer in turn, then choose from lists that have one answer"""
    while not random.choice([True, False, False]):
        pass
    print("random.choice generated a true value")
    while random.choice([True, False, True]):
        pass
    print("random.choice generated a false value")
    words = ["alpha", "alpha", "alpha"]
    picked = random.choice(words)
    print(picked)
    print(random.choice([7, 7]))


if __name__ == '__main__':
    main()
