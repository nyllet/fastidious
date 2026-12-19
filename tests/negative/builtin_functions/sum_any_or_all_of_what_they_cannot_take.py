"""sum(), any() and all() of what they cannot walk or add

python raises TypeError for most of these, in the words fastidious borrows. Two are
python that fastidious has no c++ for yet: walking a tuple, which is no range in c++,
and a start that is not a number, which python's sum() adds to with its own operator.

The expected diagnostic is checked in beside this file.
"""


def main() -> None:
    """Call sum(), any() and all() with what each cannot take"""
    numbers = [3, 1, 2]
    words = ['a', '']
    pair = (1, 2)
    print(sum(), sum(numbers, 1, 2), sum(5), sum(words), sum(pair))
    print(sum(numbers, 'x'), sum(numbers, [1]))
    print(any(), all(numbers, numbers), any(5), all(pair))


if __name__ == '__main__':
    main()
