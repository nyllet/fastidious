"""A format spec whose width is nought

python reads `{:00}` as the zero-padding flag followed by a width of nought, and pads
nothing at all - it prints `42`. c++ cannot say that: the width of a `std::format` spec
is checked while the generated project compiles and may not be zero, so a spec carried
across as written stops that project building.

**What cannot pad is dropped**, which is what python does with it. With no width to pad
to, a fill, an alignment and the `0` flag each mean nothing; the sign, the alternate
form, the precision and the type letter are what the spec was really asking for, and
they stay.

**A real width is written out from its value.** python lets it start with a zero after
the flag, reading `{:001}` as the flag and a width of 1, and c++ reads no width that
starts with one. `{:05}` stands here beside the rest along with a precision and a sign
because a spec rebuilt from its parts could quietly lose one of them, and these are the
lines that would notice.

Every arrangement a nought width can be written in is here, because the failure is in
the build rather than in the output - a spec c++ cannot read never reaches a print.
"""


def main() -> None:
    """Print numbers through specs that pad to nothing, and some that do not"""
    count = 42
    ratio = 42.5
    print(f"{count:00}")
    print(f"{count:0}")
    print(f"{count:000}")
    print(f"{count:001}")
    print(f"{count:+0004}")
    print(f"{count:00d}")
    print(f"{count:>00}")
    print(f"{ratio:00.2f}")
    print(f"{count:05}")
    print(f"{ratio:.2f}")
    print(f"{count:+}")


if __name__ == '__main__':
    main()
