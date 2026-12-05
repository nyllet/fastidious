"""A list of a class that ends with a destructor

A class declaring `__del__` - or `__enter__`/`__exit__` - becomes a c++ class with a
destructor, and such a class is moved rather than copied: a release that runs twice is
worse than a compile error, and python never copies an object implicitly either.

**A list of them is built one object at a time**, because a braced literal goes through
an `std::initializer_list`, whose elements are const and are copied out of it. So the
declaration below is written as a `std::vector<Noisy>`, a `reserve` and a `push_back`
per object, which is also the order python builds them in.

**The move is what makes `append` work, and it leaves the object it moved from inert.**
The list has room for one, so appending the second moves the first somewhere larger -
and python runs `__del__` once per object, so the hollowed-out one it left behind must
not announce anything. That is the line this test would gain if the flag guarding the
destructor stopped being written.

**Only one object is in the list when main ends**, and that is deliberate: python tears
a list down from the back where c++ destroys from the front, so a list holding two at
the end prints them in the other order. tests/extensions/list_torn_down_from_the_front.py
documents that, and this file stays a test of the list rather than of the order.

The two objects alive at the end are `got` and the one left in `kept`, and both
languages end them in the reverse of the order they were named in.
"""


class Noisy:
    """Say something as it ends"""

    def __init__(self, label: str) -> None:
        self.label = label

    def __del__(self) -> None:
        """Announce the end of this object"""
        print('gone ' + self.label)


def count_them(kept: list[Noisy]) -> int:
    """Count what it is given, which it may not change"""
    return len(kept)


def main() -> None:
    """Build a list of them, read it, add to it and take one back off"""
    kept: list[Noisy] = [Noisy('alpha')]
    print(count_them(kept))
    print(kept[0].label)
    for one in kept:
        print('walked ' + one.label)
    kept.append(Noisy('beta'))
    got = kept.pop()
    print('popped ' + got.label)


if __name__ == '__main__':
    main()
