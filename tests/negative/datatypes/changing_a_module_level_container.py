"""Changing a container the module declares

Module level holds constants - fastidious has no global variables, which is the whole
reason a name there is spelled as a constant - so a container declared there may be read
and not changed. Every line below asks to change one.

**python runs all of them and both linters are content**, so this is fastidious's own
call. Without the rule each reaches the c++ compiler instead, which answers about
qualifiers on an `inline const` the author never wrote: *passing 'const
std::vector<int>' as 'this' argument discards qualifiers*, and three more messages like
it, one per container.

The eight shapes are every way fastidious has of changing a container: a method on a
list and on a set, an element, a dict entry, a `del`, and handing one to a function that
changes it. They are reported together, sharing a pass.

tests/regression/data_types/reading_a_module_level_container.py is the other half, where
the same three containers are read.

**The rule leads somewhere, and where it leads is not refused yet.** `working = NUMBERS`
is the first thing an author reaches for after this refusal, and a second name for a
container is a second container here:

    second = first;  second.append(4)    len(first)    python 4   generated 3
    other = scores;  other["b"] = 2      len(scores)   python 2   generated 1

python binds a second *name* to the one list; `auto second = first;` copies it. mypy and
pylint are content with all of it, so it is fastidious's own call, and it is a silent
wrong answer rather than a build failure - the worse of the two by this project's own
measure. It is python's reference semantics against c++'s value semantics, so there is
no small fix: refusing every second name is heavy, reading one through a second name
being ordinary and costing nothing today; refusing only a *change* through a name bound
from another is the narrow version and the only one that pays for itself; making a
container shared is a different language.

**And one diagnostic asks for it outright.** A str, container or class instance parameter
the body rebinds is refused with *copy it into a local and change that instead* - right
for the str it was written for, python's being immutable, and wrong for a container,
where the copy leaves the caller's own list behind.

The expected diagnostics are checked in beside this file.
"""

NUMBERS = [1, 2, 3]
SEEN = {1, 2}
SCORES = {"alpha": 1}


def drop_from(given: list[int]) -> None:
    """Take the last one off what the caller handed over"""
    given.pop()


def main() -> None:
    """Ask to change each of the three, every way there is"""
    NUMBERS.append(4)
    NUMBERS.pop()
    NUMBERS[0] = 9
    SEEN.add(9)
    SEEN.discard(1)
    SCORES["beta"] = 2
    del SCORES["alpha"]
    drop_from(NUMBERS)


if __name__ == '__main__':
    main()
