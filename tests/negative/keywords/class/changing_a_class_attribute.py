"""Changing a container a class body declares

A class attribute belongs to the class rather than to any one instance, so every
instance shares it and fastidious writes it as a shared constant. It may be read and not
changed. Every line below asks to change one, through the instance and through the class
name alike, since python reads a shared attribute either way.

**python runs all of them and both linters are content**, so this is fastidious's own
call. Without the rule each reaches the c++ compiler instead, which answers in a
language the author never wrote, and with a different message for each container:
*passing 'const std::vector<int>' as 'this' argument discards qualifiers* for the list,
*no matching function for insert(int) const* for the set, *assignment of read-only
location* for an element.

The eight shapes are every way fastidious has of changing a container: a method on a
list and on a set, an element, a dict entry, a `del`, and handing one to a function that
changes it. They are reported together, sharing a pass.

What the constructor sets is a different thing and stays changeable - that is the
instance's own container, not one the class shares -
tests/regression/keywords/class/changing_an_instance_attribute.py is that half.

The expected diagnostics are checked in beside this file.
"""


def drop_from(given: list[int]) -> None:
    """Take the last one off what the caller handed over"""
    given.pop()


class Bag:
    """A bag whose body declares the three containers"""

    shared = [1, 2, 3]
    tags = {1, 2}
    scores = {"alpha": 1}

    def rummage(self) -> None:
        """Ask to change each of the three, every way there is"""
        self.shared.append(4)
        self.shared.pop()
        self.shared[0] = 9
        self.tags.add(9)
        self.tags.discard(1)
        self.scores["beta"] = 2
        del self.scores["alpha"]
        drop_from(self.shared)


def main() -> None:
    """Change what the class shares, from outside it as well"""
    bag = Bag()
    bag.rummage()
    Bag.shared.append(4)


if __name__ == '__main__':
    main()
