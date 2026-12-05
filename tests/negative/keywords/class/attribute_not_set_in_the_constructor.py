"""An attribute that __init__ does not set directly

Every object of a c++ class has the same members, so an attribute set only on some path
through the constructor - or first set by another method - would be one an object may or
may not have. There is no c++ for that, and the generated class simply does not declare
it, so the error would arrive from the c++ compiler and name something the author never
wrote.

`sometimes` below is set inside an `if`, and `later` is first set by another method.
**pylint reports the second as W0201 attribute-defined-outside-init and says nothing
about the first**; mypy accepts both, and python runs the file. So the first shape is
fastidious being stricter, on the c++ argument rather than on a linter's say-so.

Setting it at the top of `__init__` first is all it takes, and the value an object
starts with is then written down rather than implied.

**The rule is deliberately the simple one, and the simplicity is the argument.** An
attribute set on *every* branch of an if/else is one the object always has, so the
generated class could declare it safely - and the refusal of that shape is provisional
rather than decided:

    def __init__(self, flag: int) -> None:
        if flag == 2:
            self.value = 2
        else:
            self.value = 1

Accepting it means asking whether an attribute is **definitely assigned** - every branch
of every if/elif/else, and what an early return or a loop body does to the answer. Each
edge case got wrong is either a false refusal or an object with an uninitialised member,
which is worse than the compile error the rule exists to prevent. *Set at the top level*
cannot be wrong, and its diagnostic says exactly what to write.

The expected diagnostics are checked in beside this file.
"""


class Thing:
    """Holds attributes set in various places"""

    def __init__(self, flag: int) -> None:
        """Set one of them"""
        self.always = 1
        if flag == 2:
            self.sometimes = flag

    def arm(self, value: int) -> None:
        """Set another one, far too late"""
        self.later = value + self.always

    def show(self) -> None:
        """Print the one that is always there"""
        print(self.always)


def main() -> None:
    """Make one"""
    thing = Thing(1)
    thing.arm(2)
    thing.show()


if __name__ == '__main__':
    main()
