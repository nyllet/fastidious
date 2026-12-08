"""The brackets an author writes survive into the c++

The parser hands back what a pair of brackets held and keeps nothing of the brackets
themselves, so the generated code has to put them back wherever c++ would otherwise
group the operands another way:

    (1 + n) * 2       1 + n * 2 without them, which is 7 for 3 and not 8
    n - (m - 1)       n - m - 1, which subtracts the 1 instead of adding it
    x - (x - 0.1)     a float sum, which does not reassociate exactly
    "b" in (a + "c")  a call on the sum, not on its right half

**Getting the arithmetic wrong is silent**: each of those compiles and prints a number,
just not python's. The last one at least fails to compile. Brackets that change
nothing - a left operand, or one that binds tighter anyway - are left out, so the c++
reads as someone would have written it.
"""


def arithmetic(n: int, m: int, x: float) -> None:
    """Group sums and differences against what binds tighter, and against themselves"""
    print((1 + n) * 2)
    print(n * (m + 1))
    print(n - (m - 1))
    print(n - m - 1)
    print(x - (x - 0.1))
    print((n - m) * (n + m))


def joined(text: str) -> None:
    """Ask a joined str a question"""
    if "b" in (text + "c"):
        print("found")
    print((text + "c") * 2)


def main() -> None:
    """Try each grouping with values that tell them apart"""
    arithmetic(3, 2, 1.5)
    joined("ab")


if __name__ == '__main__':
    main()
