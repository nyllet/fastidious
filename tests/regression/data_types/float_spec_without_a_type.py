"""A float formatted by a spec that names no type

Without a type, python writes a float the way str() does - a whole one keeps its '.0'
- and then pads it, a number padding to the right unless told otherwise.
"""


def main() -> None:
    """Pad and round floats without naming a type"""
    whole = 3456789012.0
    two = 2.0
    part = 2.25
    big = 1234.5
    small = 0.1
    print(f"[{whole:>12}]")
    print(f"[{two:9}]")
    print(f"[{two:*^9}]")
    print(f"[{small:<6}]")
    print(f"[{two:.3}]")
    print(f"[{part:.3}]")
    print(f"[{big:.3}]")


if __name__ == '__main__':
    main()
