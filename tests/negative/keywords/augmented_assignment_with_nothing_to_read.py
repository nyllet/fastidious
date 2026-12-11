"""An augmented assignment to a name never given a value, and to a subscript

'total += 1' reads total before it writes it, so there has to be a total; python
raises UnboundLocalError. A subscripted target is not understood yet.
"""


def main() -> None:
    """Add to a name that holds nothing, and to an entry of a dict"""
    total += 1
    counts = {"a": 1}
    counts["a"] += 1
    print(counts)


if __name__ == '__main__':
    main()
