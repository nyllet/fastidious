"""An augmented assignment to a name never given a value, and to an element a call picks

'total += 1' reads total before it writes it, so there has to be a total; python
raises UnboundLocalError. 'counts[first()] += 1' makes the call once in python, and
fastidious may read the element again, which would call it twice.
"""


def first() -> str:
    """The key to count under"""
    return "a"


def main() -> None:
    """Add to a name that holds nothing, and to an entry a call picks"""
    total += 1
    counts = {"a": 1}
    counts[first()] += 1
    print(counts)


if __name__ == '__main__':
    main()
