"""An int cannot be unpacked into two names

`for first, second in values:` asks for each element to come apart into two, and c++
spells that with a structured binding - which has to know how wide the thing being
bound is and what each part means. An int is not something that comes apart.

**python rejects this file too**, at runtime: `TypeError: cannot unpack non-iterable
int object`, and mypy rejects it while reading, with `"int" object is not iterable`.
So this is not a place fastidious is stricter. What differs is where the refusal comes
from: fastidious refuses the *shape* of the loop, before any element's type is weighed.
"""


def main() -> None:
    """Try to unpack the elements of a list of ints"""
    values: list[int] = [1, 2]
    for first, second in values:
        print(first)
        print(second)


if __name__ == '__main__':
    main()
