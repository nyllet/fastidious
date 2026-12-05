"""A comparison between two values written out, which answers the same every run.

pylint reports R0133 comparison-of-constants for each of these, and R0124
comparison-with-itself where the two are written identically; mypy adds a
non-overlapping comparison for the two strs. So this is the floor rather
than fastidious being strict about it.

It covers 'in' as much as '==': asking whether 'a' is in 'abc' is as settled
as asking whether 5 equals 5.
"""


def main() -> None:
    """Ask three questions that are already answered."""
    print(5 == 5)
    print("a" == "b")
    print("a" in "abc")


if __name__ == "__main__":
    main()
