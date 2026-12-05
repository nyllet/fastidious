"""A tuple index must be written out in full

Every element of a tuple may have a different type, so `std::get<i>(t)` needs `i`
while the generated c++ is compiled - the type of the whole expression depends on it.
A variable cannot supply that, and no amount of work on fastidious would change it:
it is what distinguishes a tuple from a list. **Use a list where the index varies.**

**python accepts this**, and so do mypy and pylint - a python tuple is indexed at
runtime like any other sequence, and the static type of `t[i]` is the union of its
element types.
"""


def main() -> None:
    """Index a tuple with a variable"""
    pair: tuple[int, int] = (1, 2)
    index: int = 1
    print(pair[index])


if __name__ == '__main__':
    main()
