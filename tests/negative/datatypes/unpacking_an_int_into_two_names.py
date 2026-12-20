"""An int cannot be unpacked into two names

`for first, second in values:` asks for each element to come apart into two, and c++
spells that with a structured binding - which has to know how many parts the thing
being bound has. An int is not something that comes apart.

**python rejects this file too**, at runtime: `TypeError: cannot unpack non-iterable
int object`, and mypy rejects it while reading. fastidious says it in mypy's words,
`"int" object is not iterable`, and the diagnostic is checked in beside this file.
"""


def main() -> None:
    """Try to unpack the elements of a list of ints"""
    values: list[int] = [1, 2]
    for first, second in values:
        print(first)
        print(second)


if __name__ == '__main__':
    main()
