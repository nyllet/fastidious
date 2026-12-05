"""Arithmetic whose two operands mean nothing together

Every line below is refused by python itself, with the sentence fastidious borrows, and
mypy reports all four - so this is the floor rather than fastidious being strict.

**The first line is the one that matters.** The other three reach the c++ compiler and
are refused there, loudly, in a language the author never wrote. A str and a number
are not: `"alpha" + 1` is ordinary pointer arithmetic over the literal, so it compiles,
runs, and prints `lpha`. A silent wrong answer, which this project ranks above c++ that
will not compile - and inside a `print` it goes the other road and prints `alpha1`,
the arguments having become a stream.

Put any one of these right and the line is accepted, which is what says each is refused
for its own reason rather than by whatever came first.
"""


def main() -> None:
    """Ask for four things no arithmetic can answer"""
    label = 'alpha'
    count = 3
    values = [1, 2]
    print(label + count)
    print(label - label)
    print(count - label)
    print(values - values)


if __name__ == '__main__':
    main()
