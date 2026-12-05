"""Padding written between the sign and the digits

`f"{-12.5:.=12f}"` answers '-..12.500000': python's '=' alignment puts the fill after the
sign rather than in front of it, so the sign stays at the left edge.

**c++ has the zero fill case and no other, which is what makes the first step small.**
python reads a leading '0' as '0=', so `{:0=9f}` and `{:09f}` are one spelling to it -
and `{:09f}` is sign aware zero padding in c++ as well, both answering '-12.500000'.
fastidious already takes the second spelling and refuses the first, which is a spec
rewrite and nothing more.

What it waits for: that rewrite in `include/format_spec.hpp`, and then a decision about
the rest - an arbitrary fill character aligned after the sign has no c++ spelling at all,
so it wants a helper writing the sign, the padding and the digits itself.
"""


def main() -> None:
    """Pad after the sign, with a zero and with another character"""
    ratio = -12.5
    print(f"{ratio:0=9f}")
    print(f"{ratio:.=12f}")


if __name__ == '__main__':
    main()
