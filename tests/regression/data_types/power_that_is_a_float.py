"""A power whose answer is a float, as a module constant and as a local

`2 ** -1` is 0.5 and `2.0 ** 0.5` a square root, so both are written as std::pow or
std::sqrt. Neither is constexpr in libc++, and gcc refuses to fold one whose answer
underflows - `7 ** -704` is too small for a double and is 0.0 to python - so a power
with a float answer is a value worked out while the program runs, however written out
its operands are. An int power with both operands written out is worked out by
fastidious instead.
"""

HALF = 2 ** -1
ROOT = 2.0 ** 0.5
TINY = 7 ** -704
EIGHT = 2 ** 3


def main() -> None:
    """Print each, and the same worked out inside a function"""
    print(HALF, ROOT, TINY, EIGHT)
    quarter = 2 ** -2
    vanished = 10 ** -400
    print(quarter, vanished)


if __name__ == '__main__':
    main()
