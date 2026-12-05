"""A context manager of one's own

python's `with` separates the object's lifetime from the block; c++ RAII ties them
together, and for the common case they coincide exactly. So a `with` over a manager is
the same bare scope a file already gets, and the class carries the rest:

    __init__ + __enter__   the constructor. python runs __enter__ when the block is
                           entered, and the block is where c++ constructs the object,
                           so __enter__'s body is inlined after __init__'s and its
                           `return self` is dropped - a constructor has nothing to
                           return, the object being self already
    __exit__               the destructor, which runs however the block is left
    copies                 deleted. A class whose destructor releases something must
                           not be copied or the release runs twice, and python never
                           copies an object implicitly either

**There is no try/catch**, and that is the point: a destructor already runs on every
path out of the block, which is the whole of what `__exit__` promises when it only
cleans up. The two shapes that would need one - an `__exit__` that reads the exception,
and one that returns True to swallow it - are refused, each with its own message, and
each has a test in tests/negative/keywords/.

`__exit__`'s three exception parameters are **required by python and dropped here**,
the destructor taking none. Their annotations are the one place fastidious does not
check a type hint: `object` is what mypy --strict wants and c++ has no spelling for it,
but it never reaches c++ either. Naming one of them in the body is refused.

Printing from the destructor is what makes the order observable, which is the point of
the test: python prints entered / inside / left, and so does the c++.
"""


class Guard:
    """Announce the block it guards"""

    def __init__(self, name: str) -> None:
        """Remember what this guard is called"""
        self.name = name

    def __enter__(self) -> Guard:
        """Announce the start of the block"""
        print('entered ' + self.name)
        return self

    def __exit__(self, _kind: object, _value: object, _trace: object) -> None:
        """Announce the end of the block"""
        print('left ' + self.name)


def main() -> None:
    """Run a block under a guard"""
    with Guard('the block') as guard:
        print('inside ' + guard.name)


if __name__ == '__main__':
    main()
