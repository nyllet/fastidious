"""Constant arithmetic whose answer is too large for any c++ integer type.

python widens an integer without limit, so it answers this one and prints twenty
digits. c++ has nothing wider than a `long long`, and a constant expression that
leaves it does not compile at all - so there is no type to reach for and no literal
to fold it into, which is what separates this from a number that merely outgrows an
`int`.

Both mypy and pylint are content: the arithmetic is ordinary python and neither has a
width to object about. The refusal is fastidious's own, on the c++ it would otherwise
have to write.

One diagnostic, reported at the step that first leaves the range.
"""


def main() -> None:
    """Multiply two numbers whose product no integer can hold"""
    print(504209099 * 63337530708)


if __name__ == '__main__':
    main()
