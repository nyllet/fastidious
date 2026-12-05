"""python repeats a str or a list written in front of a count

`"-" * 40` is how python writes a separator, and `values * 2` how it doubles a list.
c++ has no `operator*` for a string or a vector at all, so both become a call to the
runtime header - the same rewrite `sorted()` and `strip()` get, and for the same
reason: the c++ shape exists, it is just not an operator.

**Either order counts**, because python takes `3 * "ab"` as readily as `"ab" * 3`, and
a rule written for one would silently not apply to the other.

**A count that is not positive answers an empty one rather than raising**, which is
python's behaviour and not an obvious guess - `"ab" * 0` and `"ab" * -2` are both `''`
there. Both are here because the negative one reaches the helper as a negative long
long, where a loop written against an unsigned count would run essentially forever.
"""


def main() -> None:
    """Repeat a str and a list, in both orders and with counts that do not repeat"""
    values = [1, 2]
    print("-" * 10)
    print("ab" * 3)
    print(3 * "ab")
    print("[" + "ab" * 0 + "]")
    print("[" + "ab" * -2 + "]")
    print(values * 2)
    print(2 * values)


if __name__ == '__main__':
    main()
