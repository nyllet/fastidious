"""Whole numbers written in hex, binary and octal

c++ writes hex and binary exactly as python does, so `0xFF` and `0b1010` are kept as
the author wrote them. Its octal is a bare leading zero, `017`, which reads as a
mistake, and `0o17` is no c++ at all, so an octal literal is written in decimal.

A literal too wide for an int is a long long, as a decimal one is, and is written
with an LL suffix: c++ makes an unsigned int of a hex or binary literal too wide for
an int and narrow enough for an unsigned one, which a count past it would wrap. What
the generated c++ says is pinned beside this file.
"""
import sys


def main() -> None:
    """Mask, combine and count with prefixed literals"""
    count = len(sys.argv)
    mask = 0xFF
    print(mask & (count + 0x100))
    print(0b1010 | count, 0o17 + count, 0X1f, 0B11, 0O7)
    widest = 0xFFFFFFFF
    print(widest + count)
    print(-0x80000000 + count)
    print(0x7FFFFFFFFFFFFFFF - count)


if __name__ == '__main__':
    main()
