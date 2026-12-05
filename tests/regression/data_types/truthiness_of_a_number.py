"""A number is false when it is zero

python's rule for a number, where tests/regression/data_types/truthiness.py covers the
containers. c++ converts a number to bool on its own, so `if count:` needs nothing -
but `not count` is the interesting half: written as `!count` it asks a c++ compiler to
read arithmetic as a truth value, and gcc objects to `!(a * b)` outright, suggesting
`!(a && b)` as what was surely meant. Asking whether the number is zero is both what
python means and what a c++ programmer would write.

**Recognised during lowering**, like the container half: `cloneAsIr()` builds the
comparison out of ir the code generator already prints, so codegen keeps its plain `!`
for every other operand. A bool is deliberately left to `!`, already being the question
rather than a number standing in for one.

**The spelling is the subject and running cannot show it** - `!count` and `count == 0`
answer the same for every value - so truthiness_of_a_number.expected-cpp is what shows
which one was written.

The counts come back from a function rather than being written here, because cppcheck
runs over the generated c++ with `--enable=all` and folds a condition it can work out
into `knownConditionTrueFalse`, which fails the suite.
"""


def size_of(text: str) -> int:
    """Answer how many bytes the text holds"""
    return len(text)


def main() -> None:
    """Ask two numbers whether they are zero, both ways round"""
    empty = size_of("")
    filled = size_of("abc")
    if not empty:
        print("empty is zero")
    if not filled:
        print("filled is zero")
    if empty:
        print("empty is not zero")
    if filled:
        print("filled is not zero")


if __name__ == '__main__':
    main()
